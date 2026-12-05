#include "../include/HttpServer.hpp"
#include "../include/JsonHelper.hpp"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <limits>
#include <random>
#include <sstream>

#ifndef _WIN32
    #include <charconv>
    #include <openssl/crypto.h>
    #include <openssl/evp.h>
    #include <openssl/hmac.h>
#endif

#ifdef _WIN32
    #define WIN32_LEAN_AND_MEAN
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #ifdef _MSC_VER
        #pragma comment(lib, "ws2_32.lib")
    #endif
    typedef SOCKET SocketHandle;
    #define INVALID_SOCK INVALID_SOCKET
    #define CLOSE_SOCKET closesocket
#else
    #include <arpa/inet.h>
    #include <netinet/in.h>
    #include <sys/socket.h>
    #include <unistd.h>
    typedef int SocketHandle;
    #define INVALID_SOCK (-1)
    #define CLOSE_SOCKET close
#endif

#ifndef _WIN32
namespace {
std::string toHex(const unsigned char* bytes, size_t size) {
    static const char digits[] = "0123456789abcdef";
    std::string result;
    result.reserve(size * 2);
    for (size_t i = 0; i < size; ++i) {
        result.push_back(digits[bytes[i] >> 4]);
        result.push_back(digits[bytes[i] & 0x0f]);
    }
    return result;
}

bool fromHex(const std::string& encoded, std::string& decoded) {
    if (encoded.size() % 2 != 0) return false;
    decoded.clear();
    decoded.reserve(encoded.size() / 2);
    auto valueOf = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    };
    for (size_t i = 0; i < encoded.size(); i += 2) {
        const int high = valueOf(encoded[i]);
        const int low = valueOf(encoded[i + 1]);
        if (high < 0 || low < 0) return false;
        decoded.push_back(static_cast<char>((high << 4) | low));
    }
    return true;
}

bool calculateSessionSignature(const std::string& secret,
                               const std::string& payload,
                               std::string& signature) {
    if (secret.size() < 32 || secret.size() > static_cast<size_t>(std::numeric_limits<int>::max())) {
        return false;
    }
    unsigned char digest[EVP_MAX_MD_SIZE];
    unsigned int digestSize = 0;
    if (!HMAC(EVP_sha256(),
              secret.data(),
              static_cast<int>(secret.size()),
              reinterpret_cast<const unsigned char*>(payload.data()),
              payload.size(),
              digest,
              &digestSize)) {
        return false;
    }
    signature.assign(reinterpret_cast<const char*>(digest), digestSize);
    return true;
}
}
#endif

HttpServer::HttpServer(int listenPort, const std::string& webRoot, LibraryManager& libManager)
    : port(listenPort), frontendDir(webRoot), manager(libManager), running(false) {}

void HttpServer::stop() {
    running = false;
}

std::string HttpServer::getMimeType(const std::string& filePath) {
    auto endsWith = [&](const std::string& ext) {
        if (filePath.size() < ext.size()) return false;
        return filePath.compare(filePath.size() - ext.size(), ext.size(), ext) == 0;
    };
    if (endsWith(".html")) return "text/html; charset=utf-8";
    if (endsWith(".css"))  return "text/css; charset=utf-8";
    if (endsWith(".js"))   return "application/javascript; charset=utf-8";
    if (endsWith(".json")) return "application/json; charset=utf-8";
    if (endsWith(".svg"))  return "image/svg+xml";
    if (endsWith(".png"))  return "image/png";
    if (endsWith(".ico"))  return "image/x-icon";
    return "application/octet-stream";
}

std::string HttpServer::getQueryParam(const std::string& queryString, const std::string& key) {
    if (queryString.empty()) return "";
    std::istringstream iss(queryString);
    std::string pair;
    while (std::getline(iss, pair, '&')) {
        size_t eq = pair.find('=');
        if (eq != std::string::npos) {
            std::string k = JsonHelper::urlDecode(pair.substr(0, eq));
            if (k == key) {
                return JsonHelper::urlDecode(pair.substr(eq + 1));
            }
        }
    }
    return "";
}

std::string HttpServer::getHeaderValue(const std::string& headers, const std::string& name) {
    std::string wanted = name;
    std::transform(wanted.begin(), wanted.end(), wanted.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    std::istringstream input(headers);
    std::string line;
    while (std::getline(input, line)) {
        const size_t colon = line.find(':');
        if (colon == std::string::npos) continue;
        std::string key = line.substr(0, colon);
        std::transform(key.begin(), key.end(), key.begin(), [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
        });
        if (key != wanted) continue;
        size_t valueStart = colon + 1;
        while (valueStart < line.size() && std::isspace(static_cast<unsigned char>(line[valueStart]))) ++valueStart;
        return line.substr(valueStart);
    }
    return "";
}

std::string HttpServer::getSessionToken(const std::string& headers) {
    const std::string cookie = getHeaderValue(headers, "Cookie");
    std::istringstream input(cookie);
    std::string part;
    while (std::getline(input, part, ';')) {
        const size_t start = part.find_first_not_of(" \t");
        if (start == std::string::npos) continue;
        part = part.substr(start);
        const size_t end = part.find_last_not_of(" \t\r\n");
        if (end == std::string::npos) continue;
        part.erase(end + 1);
        const size_t equals = part.find('=');
        if (equals != std::string::npos && part.substr(0, equals) == "sl_session") {
            return part.substr(equals + 1);
        }
    }
    return "";
}

std::string HttpServer::buildHttpResponse(int statusCode,
                                          const std::string& contentType,
                                          const std::string& body,
                                          const std::string& extraHeaders) {
    std::string statusText = "OK";
    if (statusCode == 201) statusText = "Created";
    else if (statusCode == 204) statusText = "No Content";
    else if (statusCode == 400) statusText = "Bad Request";
    else if (statusCode == 401) statusText = "Unauthorized";
    else if (statusCode == 403) statusText = "Forbidden";
    else if (statusCode == 404) statusText = "Not Found";
    else if (statusCode == 405) statusText = "Method Not Allowed";
    else if (statusCode == 500) statusText = "Internal Server Error";

    std::ostringstream res;
    res << "HTTP/1.1 " << statusCode << " " << statusText << "\r\n";
    res << "Content-Type: " << contentType << "\r\n";
    res << "Content-Length: " << body.size() << "\r\n";
    res << "Access-Control-Allow-Origin: *\r\n";
    res << "Access-Control-Allow-Methods: GET, POST, PUT, DELETE, OPTIONS\r\n";
    res << "Access-Control-Allow-Headers: Content-Type\r\n";
    res << "Cache-Control: no-store\r\n";
    res << extraHeaders;
    res << "Connection: close\r\n\r\n";
    res << body;
    return res.str();
}

std::string HttpServer::createSession(const Session& session) {
#ifndef _WIN32
    const char* configuredSecret = std::getenv("SESSION_SECRET");
    if (configuredSecret && *configuredSecret) {
        const std::string secret(configuredSecret);
        const auto expiry = std::chrono::duration_cast<std::chrono::seconds>(
            session.expiresAt.time_since_epoch()).count();
        const std::string payload = "v1|" + session.role + "|" +
                                    std::to_string(session.studentID) + "|" +
                                    std::to_string(expiry) + "|" +
                                    (session.studentName.empty()
                                         ? "-"
                                         : toHex(reinterpret_cast<const unsigned char*>(session.studentName.data()),
                                                 session.studentName.size()));
        std::string signature;
        if (!calculateSessionSignature(secret, payload, signature)) return "";
        return toHex(reinterpret_cast<const unsigned char*>(payload.data()), payload.size()) +
               "." +
               toHex(reinterpret_cast<const unsigned char*>(signature.data()), signature.size());
    }
    if (std::getenv("VERCEL")) return "";
#endif

    std::random_device random;
    std::ostringstream token;
    token << std::hex;
    for (int i = 0; i < 8; ++i) token << random();
    const std::string value = token.str();
    sessions[value] = session;
    return value;
}

bool HttpServer::resolveSession(const std::string& token, Session& session) {
    if (token.empty()) return false;
#ifndef _WIN32
    const char* configuredSecret = std::getenv("SESSION_SECRET");
    if (configuredSecret && *configuredSecret) {
        const size_t separator = token.find('.');
        if (separator == std::string::npos || token.size() > 8192) return false;

        std::string payload;
        std::string suppliedSignature;
        if (!fromHex(token.substr(0, separator), payload) ||
            !fromHex(token.substr(separator + 1), suppliedSignature)) {
            return false;
        }

        std::string expectedSignature;
        if (!calculateSessionSignature(configuredSecret, payload, expectedSignature) ||
            suppliedSignature.size() != expectedSignature.size() ||
            CRYPTO_memcmp(suppliedSignature.data(),
                          expectedSignature.data(),
                          expectedSignature.size()) != 0) {
            return false;
        }

        std::istringstream fields(payload);
        std::string version;
        std::string role;
        std::string studentIDText;
        std::string expiryText;
        std::string nameHex;
        std::string extra;
        if (!std::getline(fields, version, '|') ||
            !std::getline(fields, role, '|') ||
            !std::getline(fields, studentIDText, '|') ||
            !std::getline(fields, expiryText, '|') ||
            !std::getline(fields, nameHex, '|') ||
            std::getline(fields, extra, '|') ||
            version != "v1" ||
            (role != "admin" && role != "student")) {
            return false;
        }

        int studentID = 0;
        long long expiry = 0;
        const auto studentResult = std::from_chars(
            studentIDText.data(), studentIDText.data() + studentIDText.size(), studentID);
        const auto expiryResult = std::from_chars(
            expiryText.data(), expiryText.data() + expiryText.size(), expiry);
        std::string studentName;
        if (studentResult.ec != std::errc() ||
            studentResult.ptr != studentIDText.data() + studentIDText.size() ||
            expiryResult.ec != std::errc() ||
            expiryResult.ptr != expiryText.data() + expiryText.size() ||
            (nameHex != "-" && !fromHex(nameHex, studentName)) ||
            (role == "student" && (studentID <= 0 || studentName.empty() || studentName.size() > 60)) ||
            expiry <= std::chrono::duration_cast<std::chrono::seconds>(
                          std::chrono::system_clock::now().time_since_epoch()).count()) {
            return false;
        }

        session.role = role;
        session.studentID = studentID;
        session.studentName = studentName;
        session.expiresAt = std::chrono::system_clock::time_point(std::chrono::seconds(expiry));
        return true;
    }
    if (std::getenv("VERCEL")) return false;
#endif

    const auto sessionIt = sessions.find(token);
    if (sessionIt == sessions.end()) return false;
    if (sessionIt->second.expiresAt <= std::chrono::system_clock::now()) {
        sessions.erase(sessionIt);
        return false;
    }
    session = sessionIt->second;
    return true;
}

std::string HttpServer::serveStaticFile(const std::string& path,
                                        int& statusCode,
                                        std::string& contentType) const {
    std::string rel = path;
    if (rel.empty() || rel == "/") rel = "/index.html";
    if (rel.find("..") != std::string::npos) {
        statusCode = 403;
        contentType = "text/plain";
        return "Forbidden";
    }

    std::string fullPath = frontendDir + rel;
    std::ifstream file(fullPath, std::ios::binary);
    if (!file.is_open()) {
        // Fallback to index.html for clean SPA navigation if not an asset
        if (rel.find('.') == std::string::npos) {
            fullPath = frontendDir + "/index.html";
            file.open(fullPath, std::ios::binary);
        }
        if (!file.is_open()) {
            statusCode = 404;
            contentType = "text/plain";
            return "File not found: " + rel;
        }
    }

    std::ostringstream buf;
    buf << file.rdbuf();
    statusCode = 200;
    contentType = getMimeType(fullPath);
    return buf.str();
}

std::string HttpServer::routeApi(const std::string& method,
                                 const std::string& path,
                                 const std::string& queryString,
                                 const std::string& body,
                                 const std::string& sessionToken,
                                 const Session* session,
                                 int& statusCode,
                                 std::string& responseHeaders) {
    statusCode = 200;

    if (method == "POST" && path == "/api/login/student") {
        const auto obj = JsonHelper::parseObject(body);
        const int studentID = JsonHelper::toInt(obj, "studentID", 0);
        const std::string name = JsonHelper::toStr(obj, "name");
        StudentRecord student;
        std::string message;
        if (!manager.authenticateStudent(studentID, name, student, message)) {
            statusCode = 400;
            return "{\"error\":" + JsonHelper::quote(message) + "}";
        }
        Session newSession;
        newSession.role = "student";
        newSession.studentID = student.studentID;
        newSession.studentName = student.name;
        newSession.expiresAt = std::chrono::system_clock::now() + std::chrono::hours(8);
        const std::string token = createSession(newSession);
        if (token.empty()) {
            statusCode = 500;
            return "{\"error\":\"Session signing is unavailable. Set SESSION_SECRET to at least 32 characters.\"}";
        }
        responseHeaders = "Set-Cookie: sl_session=" + token +
                          "; Path=/; HttpOnly; SameSite=Lax; Max-Age=28800" +
                          std::string(std::getenv("VERCEL") ? "; Secure" : "") + "\r\n";
        return "{\"success\":true,\"role\":\"student\",\"studentID\":" +
               std::to_string(student.studentID) + ",\"studentName\":" +
               JsonHelper::quote(student.name) + "}";
    }

    if (method == "POST" && path == "/api/login/admin") {
        const auto obj = JsonHelper::parseObject(body);
        const char* configuredPassword = std::getenv("SMART_LIBRARY_ADMIN_PASSWORD");
        const std::string expectedPassword = configuredPassword ? configuredPassword : "admin123";
        if (JsonHelper::toStr(obj, "password") != expectedPassword) {
            statusCode = 401;
            return "{\"error\":\"Incorrect admin password.\"}";
        }
        Session newSession;
        newSession.role = "admin";
        newSession.expiresAt = std::chrono::system_clock::now() + std::chrono::hours(8);
        const std::string token = createSession(newSession);
        if (token.empty()) {
            statusCode = 500;
            return "{\"error\":\"Session signing is unavailable. Set SESSION_SECRET to at least 32 characters.\"}";
        }
        responseHeaders = "Set-Cookie: sl_session=" + token +
                          "; Path=/; HttpOnly; SameSite=Lax; Max-Age=28800" +
                          std::string(std::getenv("VERCEL") ? "; Secure" : "") + "\r\n";
        return "{\"success\":true,\"role\":\"admin\"}";
    }

    if (method == "POST" && path == "/api/logout") {
        if (!sessionToken.empty()) sessions.erase(sessionToken);
        responseHeaders = "Set-Cookie: sl_session=; Path=/; HttpOnly; SameSite=Lax; Max-Age=0" +
                          std::string(std::getenv("VERCEL") ? "; Secure" : "") + "\r\n";
        return "{\"success\":true}";
    }

    if (method == "GET" && path == "/api/me") {
        if (!session) return "{\"role\":null}";
        if (session->role == "student") {
            return "{\"role\":\"student\",\"studentID\":" +
                   std::to_string(session->studentID) + ",\"studentName\":" +
                   JsonHelper::quote(session->studentName) + "}";
        }
        return "{\"role\":\"admin\"}";
    }

    if (method == "GET" && path == "/api/health") {
        return "{\"status\":\"ok\",\"backend\":\"C++17 Smart Library Engine\"}";
    }

    const bool isAdmin = session && session->role == "admin";
    const bool isStudent = session && session->role == "student";
    if (!isAdmin && !isStudent) {
        statusCode = 401;
        return "{\"error\":\"Please sign in to access the library.\"}";
    }

    if (method == "GET" && path == "/api/student/dashboard") {
        if (!isStudent) {
            statusCode = 403;
            return "{\"error\":\"Student access required.\"}";
        }
        return manager.getStudentDashboardJson(session->studentID);
    }

    if (method == "GET" && path == "/api/student/loans") {
        if (!isStudent) {
            statusCode = 403;
            return "{\"error\":\"Student access required.\"}";
        }
        return manager.getStudentLoansJson(session->studentID, false);
    }

    if (method == "GET" && path == "/api/student/history") {
        if (!isStudent) {
            statusCode = 403;
            return "{\"error\":\"Student access required.\"}";
        }
        return manager.getStudentLoansJson(session->studentID, true);
    }

    if (method == "GET" && path == "/api/student/requests") {
        if (!isStudent) {
            statusCode = 403;
            return "{\"error\":\"Student access required.\"}";
        }
        return manager.getStudentRequestsJson(session->studentID);
    }

    if (method == "POST" && path == "/api/student/issue") {
        if (!isStudent) {
            statusCode = 403;
            return "{\"error\":\"Student access required.\"}";
        }
        const auto obj = JsonHelper::parseObject(body);
        const int bookID = JsonHelper::toInt(obj, "bookID", 0);
        std::string message;
        const bool ok = manager.issueBook(bookID, session->studentName, message, true, session->studentID);
        if (!ok) statusCode = 400;
        return "{\"success\":" + std::string(ok ? "true" : "false") +
               ",\"message\":" + JsonHelper::quote(message) + "}";
    }

    if (method == "POST" && path == "/api/student/return") {
        if (!isStudent) {
            statusCode = 403;
            return "{\"error\":\"Student access required.\"}";
        }
        const auto obj = JsonHelper::parseObject(body);
        const int bookID = JsonHelper::toInt(obj, "bookID", 0);
        std::string message;
        const bool ok = manager.returnBook(bookID, message, true, session->studentID);
        if (!ok) statusCode = 400;
        return "{\"success\":" + std::string(ok ? "true" : "false") +
               ",\"message\":" + JsonHelper::quote(message) + "}";
    }

    if (method == "GET" && path == "/api/students") {
        if (!isAdmin) {
            statusCode = 403;
            return "{\"error\":\"Admin access required.\"}";
        }
        return manager.getStudentsJson();
    }

    if (method == "POST" && path == "/api/racks") {
        if (!isAdmin) {
            statusCode = 403;
            return "{\"error\":\"Admin access required.\"}";
        }
        const auto obj = JsonHelper::parseObject(body);
        std::string message;
        const bool ok = manager.addRack(
            JsonHelper::toStr(obj, "rackCode"),
            JsonHelper::toStr(obj, "subject"),
            JsonHelper::toInt(obj, "shelves", 5),
            JsonHelper::toInt(obj, "shelfCapacity", 10),
            message);
        if (!ok) statusCode = 400;
        return "{\"success\":" + std::string(ok ? "true" : "false") +
               ",\"message\":" + JsonHelper::quote(message) + "}";
    }

    if (method == "DELETE" && path == "/api/racks") {
        if (!isAdmin) {
            statusCode = 403;
            return "{\"error\":\"Admin access required.\"}";
        }
        std::string message;
        const bool ok = manager.deleteRack(getQueryParam(queryString, "code"), message);
        if (!ok) statusCode = 400;
        return "{\"success\":" + std::string(ok ? "true" : "false") +
               ",\"message\":" + JsonHelper::quote(message) + "}";
    }

    if (method == "GET" && path == "/api/dashboard") {
        if (!isAdmin) {
            statusCode = 403;
            return "{\"error\":\"Admin access required.\"}";
        }
        return manager.getDashboardJson();
    }

    if (method == "GET" && path == "/api/racks") {
        std::string inc = getQueryParam(queryString, "includeNodes");
        bool includeNodes = (inc != "false" && inc != "0");
        return manager.getAllRacksJson(includeNodes);
    }

    if (method == "GET" && path == "/api/rack") {
        std::string id = getQueryParam(queryString, "id");
        std::string sortBy = getQueryParam(queryString, "sortBy");
        std::string sortOrder = getQueryParam(queryString, "sortOrder");
        return manager.getSingleRackJson(id, sortBy, sortOrder);
    }

    if (method == "GET" && path == "/api/books") {
        std::string subject = getQueryParam(queryString, "subject");
        std::string sortBy = getQueryParam(queryString, "sortBy");
        std::string sortOrder = getQueryParam(queryString, "sortOrder");
        return manager.getBooksJson(subject, sortBy, sortOrder);
    }

    if (method == "POST" && path == "/api/books") {
        if (!isAdmin) {
            statusCode = 403;
            return "{\"error\":\"Admin access required.\"}";
        }
        auto obj = JsonHelper::parseObject(body);
        int bookID = JsonHelper::toInt(obj, "bookID", 0);
        std::string title = JsonHelper::toStr(obj, "title");
        std::string author = JsonHelper::toStr(obj, "author");
        std::string subject = JsonHelper::toStr(obj, "subject");
        if (subject.empty()) subject = JsonHelper::toStr(obj, "rack");
        std::string shelf = JsonHelper::toStr(obj, "shelfNumber", "Shelf 01");
        std::string color = JsonHelper::toStr(obj, "spineColor");

        std::string msg;
        bool ok = manager.addBook(bookID, title, author, subject, shelf, color, msg, true);
        if (!ok) statusCode = 400;
        return "{\"success\":" + std::string(ok ? "true" : "false") +
               ",\"message\":" + JsonHelper::quote(msg) + "}";
    }

    if (method == "PUT" && path == "/api/books") {
        if (!isAdmin) {
            statusCode = 403;
            return "{\"error\":\"Admin access required.\"}";
        }
        auto obj = JsonHelper::parseObject(body);
        int bookID = JsonHelper::toInt(obj, "bookID", 0);
        std::string title = JsonHelper::toStr(obj, "title");
        std::string author = JsonHelper::toStr(obj, "author");
        std::string subject = JsonHelper::toStr(obj, "subject");
        std::string shelf = JsonHelper::toStr(obj, "shelfNumber");
        std::string color = JsonHelper::toStr(obj, "spineColor");

        std::string msg;
        bool ok = manager.updateBook(bookID, title, author, subject, shelf, color, msg);
        if (!ok) statusCode = 400;
        return "{\"success\":" + std::string(ok ? "true" : "false") +
               ",\"message\":" + JsonHelper::quote(msg) + "}";
    }

    if (method == "DELETE" && path == "/api/books") {
        if (!isAdmin) {
            statusCode = 403;
            return "{\"error\":\"Admin access required.\"}";
        }
        int bookID = 0;
        std::string idParam = getQueryParam(queryString, "id");
        if (!idParam.empty()) {
            try { bookID = std::stoi(idParam); } catch (...) { bookID = 0; }
        }
        if (bookID <= 0 && !body.empty()) {
            auto obj = JsonHelper::parseObject(body);
            bookID = JsonHelper::toInt(obj, "bookID", 0);
        }

        std::string msg;
        bool ok = manager.deleteBook(bookID, msg, true);
        if (!ok) statusCode = 400;
        return "{\"success\":" + std::string(ok ? "true" : "false") +
               ",\"message\":" + JsonHelper::quote(msg) + "}";
    }

    if (method == "GET" && path == "/api/search") {
        std::string q = getQueryParam(queryString, "q");
        std::string mode = getQueryParam(queryString, "mode");
        std::string subject = getQueryParam(queryString, "subject");
        std::string sortBy = getQueryParam(queryString, "sortBy");
        std::string sortOrder = getQueryParam(queryString, "sortOrder");
        return manager.getSearchJson(q, mode, subject, sortBy, sortOrder);
    }

    if (method == "GET" && path == "/api/circulation") {
        if (!isAdmin) {
            statusCode = 403;
            return "{\"error\":\"Admin access required.\"}";
        }
        return manager.getCirculationJson();
    }

    if (method == "POST" && path == "/api/issue") {
        if (!isAdmin) {
            statusCode = 403;
            return "{\"error\":\"Admin access required.\"}";
        }
        auto obj = JsonHelper::parseObject(body);
        int bookID = JsonHelper::toInt(obj, "bookID", 0);
        std::string borrower = JsonHelper::toStr(obj, "borrowerName");
        if (borrower.empty()) borrower = JsonHelper::toStr(obj, "studentName");
        int studentID = JsonHelper::toInt(obj, "studentID", 0);

        std::string msg;
        if (studentID > 0) {
            StudentRecord student;
            std::string authMessage;
            if (!manager.authenticateStudent(studentID, borrower, student, authMessage)) {
                statusCode = 400;
                return "{\"success\":false,\"message\":" + JsonHelper::quote(authMessage) + "}";
            }
        }
        bool ok = manager.issueBook(bookID, borrower, msg, true, studentID);
        if (!ok) statusCode = 400;
        return "{\"success\":" + std::string(ok ? "true" : "false") +
               ",\"message\":" + JsonHelper::quote(msg) + "}";
    }

    if (method == "POST" && path == "/api/return") {
        if (!isAdmin) {
            statusCode = 403;
            return "{\"error\":\"Admin access required.\"}";
        }
        auto obj = JsonHelper::parseObject(body);
        int bookID = JsonHelper::toInt(obj, "bookID", 0);
        std::string msg;
        bool ok = manager.returnBook(bookID, msg, true);
        if (!ok) statusCode = 400;
        return "{\"success\":" + std::string(ok ? "true" : "false") +
               ",\"message\":" + JsonHelper::quote(msg) + "}";
    }

    if (method == "POST" && path == "/api/queue/enqueue") {
        if (!isStudent) {
            statusCode = 403;
            return "{\"error\":\"Student access required.\"}";
        }
        auto obj = JsonHelper::parseObject(body);
        int bookID = JsonHelper::toInt(obj, "bookID", 0);
        const std::string sName = session->studentName;
        const std::string sId = std::to_string(session->studentID);

        std::string msg;
        int reqId = manager.enqueueIssueRequest(bookID, sName, sId, msg);
        bool ok = (reqId > 0);
        if (!ok) statusCode = 400;
        return "{\"success\":" + std::string(ok ? "true" : "false") +
               ",\"requestID\":" + std::to_string(reqId) +
               ",\"message\":" + JsonHelper::quote(msg) + "}";
    }

    if (method == "POST" && path == "/api/queue/process") {
        if (!isAdmin) {
            statusCode = 403;
            return "{\"error\":\"Admin access required.\"}";
        }
        std::string msg;
        bool ok = manager.processNextIssueRequest(msg);
        if (!ok) statusCode = 400;
        return "{\"success\":" + std::string(ok ? "true" : "false") +
               ",\"message\":" + JsonHelper::quote(msg) + "}";
    }

    if (method == "POST" && path == "/api/queue/resolve") {
        if (!isAdmin) {
            statusCode = 403;
            return "{\"error\":\"Admin access required.\"}";
        }
        auto obj = JsonHelper::parseObject(body);
        int requestID = JsonHelper::toInt(obj, "requestID", 0);
        std::string action = JsonHelper::toStr(obj, "action");
        if (action != "accept" && action != "reject") {
            statusCode = 400;
            return "{\"error\":\"Action must be accept or reject.\"}";
        }
        std::string msg;
        bool ok = manager.resolveIssueRequest(requestID, action == "accept", msg);
        if (!ok) statusCode = 400;
        return "{\"success\":" + std::string(ok ? "true" : "false") +
               ",\"message\":" + JsonHelper::quote(msg) + "}";
    }

    if (method == "POST" && path == "/api/stack/undo") {
        if (!isAdmin) {
            statusCode = 403;
            return "{\"error\":\"Admin access required.\"}";
        }
        std::string msg;
        bool ok = manager.undoLastOperation(msg);
        if (!ok) statusCode = 400;
        return "{\"success\":" + std::string(ok ? "true" : "false") +
               ",\"message\":" + JsonHelper::quote(msg) + "}";
    }

    if (method == "GET" && path == "/api/dsa") {
        if (!isAdmin) {
            statusCode = 403;
            return "{\"error\":\"Admin access required.\"}";
        }
        std::string rack = getQueryParam(queryString, "rack");
        std::string traceStr = getQueryParam(queryString, "traceId");
        int traceId = 0;
        if (!traceStr.empty()) {
            try { traceId = std::stoi(traceStr); } catch (...) { traceId = 0; }
        }
        return manager.getDsaSnapshotJson(rack, traceId);
    }

    if (method == "GET" && path == "/api/statistics") {
        if (!isAdmin) {
            statusCode = 403;
            return "{\"error\":\"Admin access required.\"}";
        }
        return manager.getStatisticsJson();
    }

    if (method == "GET" && path == "/api/settings") {
        if (!isAdmin) {
            statusCode = 403;
            return "{\"error\":\"Admin access required.\"}";
        }
        return manager.getSettingsJson();
    }

    if (method == "POST" && path == "/api/settings") {
        if (!isAdmin) {
            statusCode = 403;
            return "{\"error\":\"Admin access required.\"}";
        }
        auto obj = JsonHelper::parseObject(body);
        int shelves = JsonHelper::toInt(obj, "shelvesPerRack", 5);
        int cap = JsonHelper::toInt(obj, "shelfCapacity", 10);
        std::string msg;
        bool ok = manager.updateSettings(shelves, cap, msg);
        if (!ok) statusCode = 400;
        return "{\"success\":" + std::string(ok ? "true" : "false") +
               ",\"message\":" + JsonHelper::quote(msg) + "}";
    }

    if (method == "POST" && path == "/api/reset-sample") {
        if (!isAdmin) {
            statusCode = 403;
            return "{\"error\":\"Admin access required.\"}";
        }
        std::string msg;
        bool ok = manager.resetToSampleData(msg);
        return "{\"success\":" + std::string(ok ? "true" : "false") +
               ",\"message\":" + JsonHelper::quote(msg) + "}";
    }

    statusCode = 404;
    return "{\"error\":\"Unknown API endpoint\"}";
}

std::string HttpServer::handleRequest(const std::string& method,
                                      const std::string& fullPath,
                                      const std::string& headers,
                                      const std::string& body) {
    if (method == "OPTIONS") {
        return buildHttpResponse(204, "text/plain", "");
    }

    std::string path = fullPath;
    std::string query;
    size_t qPos = fullPath.find('?');
    if (qPos != std::string::npos) {
        path = fullPath.substr(0, qPos);
        query = fullPath.substr(qPos + 1);
    }

    if (path.rfind("/api/", 0) == 0) {
        int statusCode = 200;
        std::string responseHeaders;
        const std::string token = getSessionToken(headers);
        Session sessionData;
        Session* session = resolveSession(token, sessionData) ? &sessionData : nullptr;
        std::string json = routeApi(method, path, query, body, token, session,
                                    statusCode, responseHeaders);
        return buildHttpResponse(statusCode, "application/json; charset=utf-8",
                                 json, responseHeaders);
    }

    int statusCode = 200;
    std::string contentType = "text/html; charset=utf-8";
    std::string content = serveStaticFile(path, statusCode, contentType);
    return buildHttpResponse(statusCode, contentType, content);
}

bool HttpServer::start() {
#ifdef _WIN32
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "WSAStartup failed.\n";
        return false;
    }
#endif

    SocketHandle serverSock = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSock == INVALID_SOCK) {
        std::cerr << "Failed to create socket.\n";
#ifdef _WIN32
        WSACleanup();
#endif
        return false;
    }

    int opt = 1;
    setsockopt(serverSock, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&opt), sizeof(opt));

    sockaddr_in addr;
    std::memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(static_cast<uint16_t>(port));

    if (bind(serverSock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        std::cerr << "Failed to bind port " << port << ". Is another server already running?\n";
        CLOSE_SOCKET(serverSock);
#ifdef _WIN32
        WSACleanup();
#endif
        return false;
    }

    if (listen(serverSock, 32) < 0) {
        std::cerr << "Failed to listen on port " << port << ".\n";
        CLOSE_SOCKET(serverSock);
#ifdef _WIN32
        WSACleanup();
#endif
        return false;
    }

    running = true;
    std::cout << "=================================================================\n";
    std::cout << "  Smart Library\n";
    std::cout << "  Library server running at: http://localhost:" << port << "\n";
    std::cout << "  Serving Frontend from: " << frontendDir << "\n";
    std::cout << "  Press Ctrl+C to stop the server.\n";
    std::cout << "=================================================================\n";

    while (running) {
        sockaddr_in clientAddr;
#ifdef _WIN32
        int clientLen = sizeof(clientAddr);
#else
        socklen_t clientLen = sizeof(clientAddr);
#endif
        SocketHandle clientSock = accept(serverSock, reinterpret_cast<sockaddr*>(&clientAddr), &clientLen);
        if (clientSock == INVALID_SOCK) continue;

        // Read HTTP headers and body safely
        std::string rawRequest;
        char buffer[4096];
        size_t headerEndPos = std::string::npos;
        size_t contentLength = 0;

        while (true) {
            int bytesRead = recv(clientSock, buffer, sizeof(buffer), 0);
            if (bytesRead <= 0) break;
            rawRequest.append(buffer, static_cast<size_t>(bytesRead));

            if (headerEndPos == std::string::npos) {
                headerEndPos = rawRequest.find("\r\n\r\n");
                if (headerEndPos != std::string::npos) {
                    std::string headers = rawRequest.substr(0, headerEndPos);
                    std::string lowerHeaders = headers;
                    std::transform(lowerHeaders.begin(), lowerHeaders.end(), lowerHeaders.begin(),
                                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
                    size_t clPos = lowerHeaders.find("content-length:");
                    if (clPos != std::string::npos) {
                        size_t lineEnd = lowerHeaders.find("\r\n", clPos);
                        std::string lenStr = lowerHeaders.substr(clPos + 15, lineEnd - (clPos + 15));
                        try { contentLength = static_cast<size_t>(std::stoul(lenStr)); } catch (...) { contentLength = 0; }
                    }
                }
            }

            if (headerEndPos != std::string::npos) {
                size_t totalNeeded = headerEndPos + 4 + contentLength;
                if (rawRequest.size() >= totalNeeded) break;
            }
        }

        if (!rawRequest.empty() && headerEndPos != std::string::npos) {
            size_t firstLineEnd = rawRequest.find("\r\n");
            std::string requestLine = rawRequest.substr(0, firstLineEnd);
            std::istringstream rl(requestLine);
            std::string method, fullPath;
            rl >> method >> fullPath;

            std::string body;
            if (contentLength > 0 && rawRequest.size() >= headerEndPos + 4) {
                size_t available = rawRequest.size() - (headerEndPos + 4);
                size_t toTake = std::min(contentLength, available);
                body = rawRequest.substr(headerEndPos + 4, toTake);
            }

            const std::string requestHeaders = rawRequest.substr(0, headerEndPos);
            std::string response = handleRequest(method, fullPath, requestHeaders, body);
            size_t totalSent = 0;
            while (totalSent < response.size()) {
                int sent = send(clientSock,
                                response.data() + totalSent,
                                static_cast<int>(response.size() - totalSent),
                                0);
                if (sent <= 0) break;
                totalSent += static_cast<size_t>(sent);
            }
        }

        CLOSE_SOCKET(clientSock);
    }

    CLOSE_SOCKET(serverSock);
#ifdef _WIN32
    WSACleanup();
#endif
    return true;
}
