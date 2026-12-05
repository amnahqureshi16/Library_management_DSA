#ifndef HTTP_SERVER_HPP
#define HTTP_SERVER_HPP

#include "LibraryManager.hpp"
#include <chrono>
#include <string>
#include <unordered_map>

/**
 * Lightweight, cross-platform C++17 HTTP/1.1 Server (Winsock2 on Windows, POSIX on Linux/macOS).
 * Serves static frontend assets (HTML, CSS, JS) and routes JSON REST API requests
 * directly to the in-memory C++ LibraryManager data structures.
 */
class HttpServer {
private:
    struct Session {
        std::string role;
        int studentID = 0;
        std::string studentName;
        std::chrono::system_clock::time_point expiresAt;
    };

    int port;
    std::string frontendDir;
    LibraryManager& manager;
    bool running;
    std::unordered_map<std::string, Session> sessions;

    std::string handleRequest(const std::string& method,
                              const std::string& fullPath,
                              const std::string& headers,
                              const std::string& body);

    std::string routeApi(const std::string& method,
                         const std::string& path,
                         const std::string& queryString,
                         const std::string& body,
                         const std::string& sessionToken,
                         const Session* session,
                         int& statusCode,
                         std::string& responseHeaders);

    std::string serveStaticFile(const std::string& path,
                                int& statusCode,
                                std::string& contentType) const;

    static std::string getMimeType(const std::string& filePath);
    static std::string getQueryParam(const std::string& queryString, const std::string& key);
    static std::string getHeaderValue(const std::string& headers, const std::string& name);
    static std::string getSessionToken(const std::string& headers);
    bool resolveSession(const std::string& token, Session& session);
    static std::string buildHttpResponse(int statusCode,
                                         const std::string& contentType,
                                         const std::string& body,
                                         const std::string& extraHeaders = "");
    std::string createSession(const Session& session);

public:
    HttpServer(int listenPort, const std::string& webRoot, LibraryManager& libManager);
    bool start();
    void stop();
};

#endif // HTTP_SERVER_HPP
