#include "../include/LibraryManager.hpp"
#include "../include/JsonHelper.hpp"
#include <algorithm>
#include <cctype>
#include <chrono>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

LibraryManager::LibraryManager(const std::string& dataDirectory)
    : MathematicsRack("MTH-01", "Mathematics & Applied Sciences", "MathematicsRack", 5, 10),
      EnglishRack("LIT-01", "English Language & Literature", "EnglishRack", 5, 10),
      PhysicsRack("PHY-01", "Physics & Astronomy", "PhysicsRack", 5, 10),
      ChemistryRack("CHM-01", "Chemistry & Chemical Sciences", "ChemistryRack", 5, 10),
      ComputerScienceRack("CSE-01", "Computer Science & Information Technology", "ComputerScienceRack", 5, 10),
      BBARack("BUS-01", "Business Administration & Management", "BBARack", 5, 10),
      AccountingRack("FIN-01", "Accounting, Finance & Auditing", "AccountingRack", 5, 10),
      EconomicsRack("ECO-01", "Economics & Public Policy", "EconomicsRack", 5, 10),
      PsychologyRack("PSY-01", "Psychology & Behavioral Sciences", "PsychologyRack", 5, 10),
      SociologyRack("SOC-01", "Sociology & Social Research", "SociologyRack", 5, 10),
      UrduFictionRack("URD-01", "Urdu Fiction", "UrduFictionRack", 5, 10),
      EnglishFictionRack("ENG-01", "English Fiction", "EnglishFictionRack", 5, 10),
      activityStack(50),
      nextTransactionID(1),
      dataDir(dataDirectory) {
    booksDbPath = dataDir + "/library_books.db";
    sampleDbPath = dataDir + "/sample_books.db";
    configFilePath = dataDir + "/library_config.cfg";
    studentsDbPath = dataDir + "/students.db";
    loansDbPath = dataDir + "/loan_history.db";
    requestsDbPath = dataDir + "/issue_requests.db";
    customRacksDbPath = dataDir + "/custom_racks.db";
    demoSeedMarkerPath = dataDir + "/demo_data_seeded.flag";
}

std::vector<RackLinkedList*> LibraryManager::getAllRackPtrs() {
    std::vector<RackLinkedList*> racks = {
        &MathematicsRack,
        &EnglishRack,
        &PhysicsRack,
        &ChemistryRack,
        &ComputerScienceRack,
        &BBARack,
        &AccountingRack,
        &EconomicsRack,
        &PsychologyRack,
        &SociologyRack,
        &UrduFictionRack,
        &EnglishFictionRack
    };
    for (const auto& rack : customRacks) racks.push_back(rack.get());
    return racks;
}

std::vector<const RackLinkedList*> LibraryManager::getAllRackPtrsConst() const {
    std::vector<const RackLinkedList*> racks = {
        &MathematicsRack,
        &EnglishRack,
        &PhysicsRack,
        &ChemistryRack,
        &ComputerScienceRack,
        &BBARack,
        &AccountingRack,
        &EconomicsRack,
        &PsychologyRack,
        &SociologyRack,
        &UrduFictionRack,
        &EnglishFictionRack
    };
    for (const auto& rack : customRacks) racks.push_back(rack.get());
    return racks;
}

std::string LibraryManager::toLower(const std::string& s) {
    std::string out = s;
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return out;
}

std::string LibraryManager::currentTimestamp() {
    std::time_t now = std::time(nullptr);
    std::tm* tmPtr = std::localtime(&now);
    char buf[32];
    if (tmPtr && std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", tmPtr)) {
        return std::string(buf);
    }
    return "2026-01-01 00:00:00";
}

std::string LibraryManager::pickDefaultSpineColor(int bookID, const std::string& subject) {
    static const char* palette[] = {
        "#1E3A5F", // Deep Oxford Navy
        "#7C2D36", // Classic Burgundy
        "#2F5D50", // Library Forest Green
        "#8B5A2B", // Warm Leather Tan
        "#4A3F6B", // Academic Plum
        "#2A6270", // Slate Teal
        "#9A6B2F", // Ochre Gold
        "#5D3A3A", // Mahogany
        "#365314", // Olive Scholar
        "#3B4D6B"  // Steel Indigo
    };
    size_t hash = static_cast<size_t>(bookID >= 0 ? bookID : -bookID);
    for (unsigned char c : subject) hash = hash * 31 + c;
    return palette[hash % 10];
}

RackLinkedList* LibraryManager::findRack(const std::string& rackIdentifier) {
    std::string q = toLower(rackIdentifier);
    if (q == "rack 01" || q == "mathematics") q = "mathematics & applied sciences";
    else if (q == "rack 02" || q == "english" || q == "english literature") q = "english language & literature";
    else if (q == "rack 03" || q == "physics") q = "physics & astronomy";
    else if (q == "rack 04" || q == "chemistry") q = "chemistry & chemical sciences";
    else if (q == "rack 05" || q == "cs" || q == "computer science") q = "computer science & information technology";
    else if (q == "rack 06" || q == "bba" || q == "business administration" || q == "business administration (bba)") q = "business administration & management";
    else if (q == "rack 07" || q == "accounting" || q == "accounting and finance" || q == "accounting & finance") q = "accounting, finance & auditing";
    else if (q == "rack 08" || q == "economics") q = "economics & public policy";
    else if (q == "rack 09" || q == "psychology") q = "psychology & behavioral sciences";
    else if (q == "rack 10" || q == "sociology") q = "sociology & social research";

    for (RackLinkedList* rack : getAllRackPtrs()) {
        if (toLower(rack->getRackCode()) == q ||
            toLower(rack->getSubjectName()) == q ||
            toLower(rack->getListVariableName()) == q) {
            return rack;
        }
    }
    return nullptr;
}

const RackLinkedList* LibraryManager::findRackConst(const std::string& rackIdentifier) const {
    std::string q = toLower(rackIdentifier);
    if (q == "rack 01" || q == "mathematics") q = "mathematics & applied sciences";
    else if (q == "rack 02" || q == "english" || q == "english literature") q = "english language & literature";
    else if (q == "rack 03" || q == "physics") q = "physics & astronomy";
    else if (q == "rack 04" || q == "chemistry") q = "chemistry & chemical sciences";
    else if (q == "rack 05" || q == "cs" || q == "computer science") q = "computer science & information technology";
    else if (q == "rack 06" || q == "bba" || q == "business administration" || q == "business administration (bba)") q = "business administration & management";
    else if (q == "rack 07" || q == "accounting" || q == "accounting and finance" || q == "accounting & finance") q = "accounting, finance & auditing";
    else if (q == "rack 08" || q == "economics") q = "economics & public policy";
    else if (q == "rack 09" || q == "psychology") q = "psychology & behavioral sciences";
    else if (q == "rack 10" || q == "sociology") q = "sociology & social research";

    for (const RackLinkedList* rack : getAllRackPtrsConst()) {
        if (toLower(rack->getRackCode()) == q ||
            toLower(rack->getSubjectName()) == q ||
            toLower(rack->getListVariableName()) == q) {
            return rack;
        }
    }
    return nullptr;
}

StudentRecord* LibraryManager::findStudent(int studentID) {
    auto it = std::find_if(students.begin(), students.end(), [studentID](const StudentRecord& student) {
        return student.studentID == studentID;
    });
    return it == students.end() ? nullptr : &*it;
}

const StudentRecord* LibraryManager::findStudent(int studentID) const {
    auto it = std::find_if(students.begin(), students.end(), [studentID](const StudentRecord& student) {
        return student.studentID == studentID;
    });
    return it == students.end() ? nullptr : &*it;
}

int LibraryManager::activeLoanCount(int studentID) const {
    return static_cast<int>(std::count_if(loanHistory.begin(), loanHistory.end(),
        [studentID](const LoanRecord& loan) {
            return loan.studentID == studentID && !loan.returned;
        }));
}

bool LibraryManager::finishLoan(int bookID, long long returnDate, int studentID) {
    for (auto it = loanHistory.rbegin(); it != loanHistory.rend(); ++it) {
        if (it->bookID != bookID || it->returned) continue;
        if (studentID > 0 && it->studentID != studentID) continue;
        const LoanRecord before = *it;
        const long long overdueMs = std::max(0LL, returnDate - it->dueDate);
        const long long dayMs = 24LL * 60LL * 60LL * 1000LL;
        const int overdueDays = static_cast<int>(overdueMs / dayMs);
        it->returned = true;
        it->returnDate = returnDate;
        it->fine = overdueDays * 10;
        if (saveLoanHistory()) return true;
        *it = before;
        return false;
    }
    return true;
}

std::string LibraryManager::escapeField(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (char c : s) {
        if (c == '\\') out += "\\\\";
        else if (c == '|') out += "\\p";
        else if (c == '\n') out += "\\n";
        else if (c == '\r') continue;
        else out.push_back(c);
    }
    return out;
}

std::string LibraryManager::unescapeField(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\\' && i + 1 < s.size()) {
            char n = s[i + 1];
            if (n == '\\') { out.push_back('\\'); ++i; }
            else if (n == 'p') { out.push_back('|'); ++i; }
            else if (n == 'n') { out.push_back('\n'); ++i; }
            else out.push_back(s[i]);
        } else {
            out.push_back(s[i]);
        }
    }
    return out;
}

bool LibraryManager::loadConfig() {
    std::ifstream in(configFilePath);
    if (!in.is_open()) return false;
    std::string line;
    int shelves = config.shelvesPerRack;
    int cap = config.shelfCapacity;
    while (std::getline(in, line)) {
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string k = line.substr(0, eq);
        std::string v = line.substr(eq + 1);
        try {
            if (k == "shelvesPerRack") shelves = std::stoi(v);
            else if (k == "shelfCapacity") cap = std::stoi(v);
        } catch (...) {}
    }
    if (shelves >= 1 && shelves <= 12) config.shelvesPerRack = shelves;
    if (cap >= 1 && cap <= 30) config.shelfCapacity = cap;
    for (RackLinkedList* r : getAllRackPtrs()) {
        r->setGeometry(config.shelvesPerRack, config.shelfCapacity);
    }
    return true;
}

bool LibraryManager::saveConfig() const {
    std::ofstream out(configFilePath);
    if (!out.is_open()) return false;
    out << "shelvesPerRack=" << config.shelvesPerRack << "\n";
    out << "shelfCapacity=" << config.shelfCapacity << "\n";
    return true;
}

bool LibraryManager::loadCustomRacks() {
    std::ifstream in(customRacksDbPath);
    if (!in.is_open()) return false;

    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::vector<std::string> fields;
        std::string field;
        for (char c : line) {
            if (c == '|') {
                fields.push_back(unescapeField(field));
                field.clear();
            } else {
                field.push_back(c);
            }
        }
        fields.push_back(unescapeField(field));
        if (fields.size() != 4) continue;

        int shelves = 0;
        int capacity = 0;
        try {
            shelves = std::stoi(fields[2]);
            capacity = std::stoi(fields[3]);
        } catch (const std::exception&) {
            continue;
        }
        if (shelves < 1 || shelves > 12 || capacity < 1 || capacity > 25) continue;
        if (findRack(fields[0]) || fields[0].empty() || fields[1].empty()) continue;
        customRacks.push_back(std::make_unique<RackLinkedList>(
            fields[0], fields[1], fields[0] + "Rack", shelves, capacity, true));
    }
    return true;
}

bool LibraryManager::saveCustomRacks() const {
    std::ofstream out(customRacksDbPath);
    if (!out.is_open()) return false;
    out << "# rackCode|subject|shelves|capacity\n";
    for (const auto& rack : customRacks) {
        out << escapeField(rack->getRackCode()) << "|"
            << escapeField(rack->getSubjectName()) << "|"
            << rack->getTotalShelves() << "|"
            << rack->getShelfCapacity() << "\n";
    }
    return true;
}

bool LibraryManager::loadStudents() {
    std::ifstream in(studentsDbPath);
    if (!in.is_open()) return false;
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        const size_t first = line.find('|');
        const size_t second = first == std::string::npos ? first : line.find('|', first + 1);
        if (first == std::string::npos || second == std::string::npos) continue;
        try {
            StudentRecord student;
            student.studentID = std::stoi(line.substr(0, first));
            student.name = unescapeField(line.substr(first + 1, second - first - 1));
            student.lastLogin = std::stoll(line.substr(second + 1));
            if (student.studentID > 0 && !student.name.empty() && !findStudent(student.studentID)) {
                students.push_back(student);
            }
        } catch (const std::exception&) {
            continue;
        }
    }
    return true;
}

bool LibraryManager::saveStudents() const {
    std::ofstream out(studentsDbPath);
    if (!out.is_open()) return false;
    out << "# studentID|name|lastLogin\n";
    for (const StudentRecord& student : students) {
        out << student.studentID << "|"
            << escapeField(student.name) << "|"
            << student.lastLogin << "\n";
    }
    return true;
}

bool LibraryManager::loadLoanHistory() {
    std::ifstream in(loansDbPath);
    if (!in.is_open()) return false;
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::vector<std::string> fields;
        std::string field;
        for (char c : line) {
            if (c == '|') {
                fields.push_back(unescapeField(field));
                field.clear();
            } else {
                field.push_back(c);
            }
        }
        fields.push_back(unescapeField(field));
        if (fields.size() != 9) continue;
        try {
            LoanRecord loan;
            loan.transactionID = std::stoi(fields[0]);
            loan.studentID = std::stoi(fields[1]);
            loan.studentName = fields[2];
            loan.bookID = std::stoi(fields[3]);
            loan.issueDate = std::stoll(fields[4]);
            loan.dueDate = std::stoll(fields[5]);
            loan.returnDate = std::stoll(fields[6]);
            loan.fine = std::stoi(fields[7]);
            loan.returned = fields[8] == "1";
            if (loan.transactionID > 0 && loan.studentID > 0 && loan.bookID > 0) {
                loanHistory.push_back(loan);
                nextTransactionID = std::max(nextTransactionID, loan.transactionID + 1);
            }
        } catch (const std::exception&) {
            continue;
        }
    }
    return true;
}

bool LibraryManager::saveLoanHistory() const {
    std::ofstream out(loansDbPath);
    if (!out.is_open()) return false;
    out << "# transactionID|studentID|studentName|bookID|issueDate|dueDate|returnDate|fine|returned\n";
    for (const LoanRecord& loan : loanHistory) {
        out << loan.transactionID << "|"
            << loan.studentID << "|"
            << escapeField(loan.studentName) << "|"
            << loan.bookID << "|"
            << loan.issueDate << "|"
            << loan.dueDate << "|"
            << loan.returnDate << "|"
            << loan.fine << "|"
            << (loan.returned ? "1" : "0") << "\n";
    }
    return true;
}

bool LibraryManager::loadIssueRequests() {
    std::ifstream in(requestsDbPath);
    if (!in.is_open()) return false;
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::vector<std::string> fields;
        std::string field;
        for (char c : line) {
            if (c == '|') {
                fields.push_back(unescapeField(field));
                field.clear();
            } else {
                field.push_back(c);
            }
        }
        fields.push_back(unescapeField(field));
        if (fields.size() != 5) continue;
        try {
            const int bookID = std::stoi(fields[0]);
            if (bookIndexBST.search(bookID)) {
                issueQueue.enqueue(bookID, fields[1], fields[2], fields[3], fields[4], "Restored");
            }
        } catch (const std::exception&) {
            continue;
        }
    }
    return true;
}

bool LibraryManager::saveIssueRequests() const {
    std::ofstream out(requestsDbPath);
    if (!out.is_open()) return false;
    out << "# bookID|title|subject|studentName|studentID\n";
    for (const IssueRequestNode& request : issueQueue.toVector()) {
        out << request.bookID << "|"
            << escapeField(request.bookTitle) << "|"
            << escapeField(request.subject) << "|"
            << escapeField(request.studentName) << "|"
            << escapeField(request.studentID) << "\n";
    }
    return true;
}

bool LibraryManager::loadBooksFromFile(const std::string& path,
                                       bool clearExisting,
                                       bool fillRacksToMinimum) {
    std::ifstream in(path);
    if (!in.is_open()) return false;

    if (clearExisting) {
        for (RackLinkedList* r : getAllRackPtrs()) {
            r->clear();
        }
        bookIndexBST.clear();
    }

    std::string line;
    int loaded = 0;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;

        std::vector<std::string> cols;
        std::string current;
        for (size_t i = 0; i < line.size(); ++i) {
            if (line[i] == '|') {
                cols.push_back(unescapeField(current));
                current.clear();
            } else {
                current.push_back(line[i]);
            }
        }
        cols.push_back(unescapeField(current));
        if (cols.size() < 6) continue;

        int id = 0;
        try { id = std::stoi(cols[0]); } catch (...) { continue; }

        std::string title = cols[1];
        std::string author = cols[2];
        std::string subject = cols[3];
        std::string shelf = cols[4];
        bool avail = (cols[5] == "1" || cols[5] == "true");
        std::string issuedTo = cols.size() > 6 ? cols[6] : "";
        std::string issueDate = cols.size() > 7 ? cols[7] : "";
        std::string color = (cols.size() > 8 && !cols[8].empty())
                                ? cols[8]
                                : pickDefaultSpineColor(id, subject);

        RackLinkedList* rack = findRack(subject);
        if (!rack) continue;
        if (fillRacksToMinimum && rack->countBooks() >= 10) continue;
        if (bookIndexBST.search(id)) continue;

        BookNode node(id, title, author, rack->getSubjectName(), shelf, avail, issuedTo, issueDate, color);
        std::string err;
        if (rack->insertBook(node, err)) {
            bookIndexBST.insert(id, title, author, rack->getSubjectName(), rack->getRackCode(), shelf, avail);
            ++loaded;
        }
    }
    return loaded > 0;
}

bool LibraryManager::saveBooksToFile() const {
    std::ofstream out(booksDbPath);
    if (!out.is_open()) return false;
    out << "# bookID|title|author|subject|shelfNumber|isAvailable|issuedTo|issueDate|spineColor\n";
    for (const RackLinkedList* rack : getAllRackPtrsConst()) {
        std::vector<BookRecord> books = rack->getAllBooks();
        for (const BookRecord& b : books) {
            out << b.bookID << "|"
                << escapeField(b.title) << "|"
                << escapeField(b.author) << "|"
                << escapeField(b.subject) << "|"
                << escapeField(b.shelfNumber) << "|"
                << (b.isAvailable ? "1" : "0") << "|"
                << escapeField(b.issuedTo) << "|"
                << escapeField(b.issueDate) << "|"
                << escapeField(b.spineColor) << "\n";
        }
    }
    return true;
}

void LibraryManager::seedBuiltInSampleData() {
    for (RackLinkedList* r : getAllRackPtrs()) r->clear();
    bookIndexBST.clear();

    struct SeedItem { int id; const char* title; const char* author; const char* subj; const char* shelf; bool avail; const char* borrower; const char* color; };
    static const SeedItem seeds[] = {
        {101, "Calculus", "James Stewart", "Mathematics", "Shelf 01", true, "", "#1E3A5F"},
        {102, "Linear Algebra", "Gilbert Strang", "Mathematics", "Shelf 01", true, "", "#7C2D36"},
        {103, "Discrete Mathematics", "Kenneth Rosen", "Mathematics", "Shelf 01", false, "Ayesha Khan (CS-214)", "#2F5D50"},
        {104, "Probability and Statistics", "Sheldon Ross", "Mathematics", "Shelf 02", true, "", "#8B5A2B"},
        {105, "Differential Equations", "Dennis G. Zill", "Mathematics", "Shelf 02", true, "", "#4A3F6B"},
        {106, "Engineering Mathematics", "Erwin Kreyszig", "Mathematics", "Shelf 03", true, "", "#2A6270"},
        {107, "Numerical Analysis", "Richard Burden", "Mathematics", "Shelf 03", true, "", "#9A6B2F"},
        {108, "Abstract Algebra", "David S. Dummit", "Mathematics", "Shelf 04", true, "", "#5D3A3A"},
        {109, "Real Analysis", "Walter Rudin", "Mathematics", "Shelf 04", true, "", "#365314"},
        {110, "Applied Mathematics", "J. David Logan", "Mathematics", "Shelf 05", true, "", "#3B4D6B"},
        {501, "Data Structures and Algorithms", "Thomas H. Cormen", "Computer Science", "Shelf 01", true, "", "#1E3A5F"},
        {502, "Object Oriented Programming", "Robert Lafore", "Computer Science", "Shelf 01", true, "", "#7C2D36"},
        {503, "Database Systems", "Abraham Silberschatz", "Computer Science", "Shelf 01", false, "Bilal Ahmed (SE-109)", "#2F5D50"},
        {504, "Operating Systems", "Andrew S. Tanenbaum", "Computer Science", "Shelf 02", true, "", "#8B5A2B"},
        {505, "Computer Networks", "James F. Kurose", "Computer Science", "Shelf 02", true, "", "#4A3F6B"},
        {506, "Artificial Intelligence", "Stuart Russell", "Computer Science", "Shelf 03", true, "", "#2A6270"},
        {507, "Software Engineering", "Ian Sommerville", "Computer Science", "Shelf 03", true, "", "#9A6B2F"},
        {508, "Web Development", "Jon Duckett", "Computer Science", "Shelf 04", true, "", "#5D3A3A"},
        {509, "Machine Learning", "Tom M. Mitchell", "Computer Science", "Shelf 04", true, "", "#365314"},
        {510, "Computer Architecture", "David A. Patterson", "Computer Science", "Shelf 05", true, "", "#3B4D6B"},
        {1101, "Aag Ka Darya", "Qurratulain Hyder", "Urdu Fiction", "Shelf 01", true, "", "#1E3A5F"},
        {1102, "Raja Gidh", "Bano Qudsia", "Urdu Fiction", "Shelf 01", true, "", "#7C2D36"},
        {1103, "Udaas Naslain", "Abdullah Hussain", "Urdu Fiction", "Shelf 02", true, "", "#2F5D50"},
        {1104, "Basti", "Intizar Hussain", "Urdu Fiction", "Shelf 02", true, "", "#8B5A2B"},
        {1105, "Khuda Ki Basti", "Shaukat Siddiqui", "Urdu Fiction", "Shelf 03", true, "", "#4A3F6B"},
        {1106, "Aangan", "Khadija Mastoor", "Urdu Fiction", "Shelf 03", true, "", "#2A6270"},
        {1107, "Alipur Ka Aili", "Mumtaz Mufti", "Urdu Fiction", "Shelf 04", true, "", "#9A6B2F"},
        {1108, "Peer-e-Kamil", "Umera Ahmed", "Urdu Fiction", "Shelf 04", true, "", "#5D3A3A"},
        {1109, "Zindagi Gulzar Hai", "Umera Ahmed", "Urdu Fiction", "Shelf 05", true, "", "#365314"},
        {1110, "Humsafar", "Farhat Ishtiaq", "Urdu Fiction", "Shelf 05", true, "", "#3B4D6B"},
        {1201, "Pride and Prejudice", "Jane Austen", "English Fiction", "Shelf 01", true, "", "#1E3A5F"},
        {1202, "Jane Eyre", "Charlotte Bronte", "English Fiction", "Shelf 01", true, "", "#7C2D36"},
        {1203, "Great Expectations", "Charles Dickens", "English Fiction", "Shelf 02", true, "", "#2F5D50"},
        {1204, "Frankenstein", "Mary Shelley", "English Fiction", "Shelf 02", true, "", "#8B5A2B"},
        {1205, "To Kill a Mockingbird", "Harper Lee", "English Fiction", "Shelf 03", true, "", "#4A3F6B"},
        {1206, "The Great Gatsby", "F. Scott Fitzgerald", "English Fiction", "Shelf 03", true, "", "#2A6270"},
        {1207, "Nineteen Eighty-Four", "George Orwell", "English Fiction", "Shelf 04", true, "", "#9A6B2F"},
        {1208, "The Old Man and the Sea", "Ernest Hemingway", "English Fiction", "Shelf 04", true, "", "#5D3A3A"},
        {1209, "Wuthering Heights", "Emily Bronte", "English Fiction", "Shelf 05", true, "", "#365314"},
        {1210, "The Hobbit", "J. R. R. Tolkien", "English Fiction", "Shelf 05", true, "", "#3B4D6B"}
    };

    std::string err;
    for (const auto& s : seeds) {
        RackLinkedList* r = findRack(s.subj);
        if (r) {
            BookNode node(s.id, s.title, s.author, r->getSubjectName(), s.shelf, s.avail, s.borrower, s.avail ? "" : "2026-12-01 10:15:00", s.color);
            if (r->insertBook(node, err)) {
                bookIndexBST.insert(s.id, s.title, s.author, r->getSubjectName(), r->getRackCode(), s.shelf, s.avail);
            }
        }
    }
    const std::vector<RackLinkedList*> allRacks = getAllRackPtrs();
    for (size_t rackIndex = 0; rackIndex < allRacks.size(); ++rackIndex) {
        RackLinkedList* rack = allRacks[rackIndex];
        const int shelfCapacity = std::max(1, rack->getShelfCapacity());
        for (int item = rack->countBooks(); item < 10; ++item) {
            const int shelfIndex = item / shelfCapacity + 1;
            if (shelfIndex > rack->getTotalShelves()) break;
            std::ostringstream title;
            title << rack->getSubjectName() << ": Academic Reference " << (item + 1);
            const int id = 20000 + static_cast<int>(rackIndex) * 100 + item + 1;
            const std::string shelf = std::string("Shelf ") +
                                      (shelfIndex < 10 ? "0" : "") +
                                      std::to_string(shelfIndex);
            const std::string color = pickDefaultSpineColor(id, rack->getSubjectName());
            BookNode node(id, title.str(), "University Library Reference Collection",
                          rack->getSubjectName(), shelf, true, "", "", color);
            if (rack->insertBook(node, err)) {
                bookIndexBST.insert(id, title.str(), "University Library Reference Collection",
                                    rack->getSubjectName(), rack->getRackCode(), shelf, true);
            }
        }
    }
    saveBooksToFile();
}

void LibraryManager::rebuildBST() {
    bookIndexBST.clear();
    for (const RackLinkedList* r : getAllRackPtrsConst()) {
        for (const BookRecord& b : r->getAllBooks()) {
            bookIndexBST.insert(b.bookID, b.title, b.author, b.subject, b.rackCode, b.shelfNumber, b.isAvailable);
        }
    }
}

void LibraryManager::initialize() {
    loadConfig();
    loadCustomRacks();
    loadStudents();
    loadLoanHistory();
    if (!loadBooksFromFile(booksDbPath)) {
        if (loadBooksFromFile(sampleDbPath)) {
            saveBooksToFile();
        } else {
            seedBuiltInSampleData();
        }
    } else if (loadBooksFromFile(sampleDbPath, false, true)) {
        saveBooksToFile();
    }
    loadIssueRequests();
    std::string demoDataError;
    const bool demoDataReady = seedDemoData(demoDataError);
    if (!demoDataReady) {
        std::cerr << "Demo data initialization failed: " << demoDataError << "\n";
    }
    saveConfig();
    saveStudents();
    saveLoanHistory();
    saveIssueRequests();

    activityStack.push(
        OperationType::CONFIG_UPDATE,
        "SYSTEM_INIT",
        "Initialized 12 subject collections from storage.",
        currentTimestamp(),
        false
    );
    if (demoDataReady && bookIndexBST.search(1301)) {
        activityStack.push(
            OperationType::ADD_BOOK,
            "DEMO_CATALOG",
            "Demo catalog includes additional titles across all subject racks.",
            currentTimestamp(),
            false
        );
    }
    const int demoLoanCount = static_cast<int>(std::count_if(
        loanHistory.begin(), loanHistory.end(),
        [](const LoanRecord& loan) {
            return loan.studentID >= 2401001 && loan.studentID <= 2401004;
        }));
    if (demoDataReady && demoLoanCount > 0) {
        activityStack.push(
            OperationType::ISSUE_BOOK,
            "DEMO_LOANS",
            "Loaded " + std::to_string(demoLoanCount) + " sample student loan records.",
            currentTimestamp(),
            false
        );
    }
    if (demoDataReady && !issueQueue.isEmpty()) {
        activityStack.push(
            OperationType::ENQUEUE_REQUEST,
            "DEMO_REQUESTS",
            "Loaded " + std::to_string(issueQueue.size()) + " pending requests from the saved FIFO queue.",
            currentTimestamp(),
            false
        );
    }
}

bool LibraryManager::seedDemoData(std::string& error) {
    {
        std::ifstream marker(demoSeedMarkerPath);
        std::string version;
        if (marker.is_open() && std::getline(marker, version) && version == "1") {
            return true;
        }
    }

    struct DemoBook {
        int bookID;
        const char* title;
        const char* author;
        const char* subject;
        const char* color;
    };
    static const DemoBook demoBooks[] = {
        {1301, "Numerical Linear Algebra", "Lloyd N. Trefethen", "Mathematics", "#2B5B6C"},
        {1302, "The Cambridge Companion to Modernism", "Michael Levenson", "English Literature", "#365314"},
        {1303, "Introduction to Quantum Optics", "Peter L. Knight", "Physics", "#6B3A5C"},
        {1304, "Medicinal Chemistry", "Graham L. Patrick", "Chemistry", "#2B5B6C"},
        {1305, "Programming Language Pragmatics", "Michael L. Scott", "Computer Science", "#6B3A5C"},
        {1306, "Project Management", "Harold Kerzner", "Business Administration", "#1E3A5F"},
        {1307, "Principles of Corporate Finance", "Richard A. Brealey", "Accounting and Finance", "#6B3A5C"},
        {1308, "Public Economics", "Jean Hindriks", "Economics", "#2B5B6C"},
        {1309, "The Psychology of Learning and Motivation", "Brian H. Ross", "Psychology", "#1E3A5F"},
        {1310, "Sociology of Health and Illness", "Sarah Nettleton", "Sociology", "#2B5B6C"},
        {1311, "Dastak Na Do", "Altaf Fatima", "Urdu Fiction", "#6B3A5C"},
        {1312, "Middlemarch", "George Eliot", "English Fiction", "#365314"}
    };

    for (const DemoBook& book : demoBooks) {
        if (bookIndexBST.search(book.bookID)) continue;
        RackLinkedList* rack = findRack(book.subject);
        if (!rack) {
            error = "No rack exists for demo title \"" + std::string(book.title) + "\".";
            return false;
        }

        std::string shelfNumber;
        for (int shelf = 1; shelf <= rack->getTotalShelves(); ++shelf) {
            shelfNumber = std::string("Shelf ") +
                          (shelf < 10 ? "0" : "") +
                          std::to_string(shelf);
            if (!rack->isShelfFull(shelfNumber)) break;
            shelfNumber.clear();
        }
        if (shelfNumber.empty()) {
            error = "No free shelf slot for demo title \"" + std::string(book.title) + "\".";
            return false;
        }

        std::string message;
        if (!addBook(book.bookID, book.title, book.author, book.subject,
                     shelfNumber, book.color, message, false)) {
            error = message;
            return false;
        }
    }

    struct DemoStudent {
        int studentID;
        const char* name;
    };
    static const DemoStudent demoStudents[] = {
        {2401001, "Amina Rahman"},
        {2401002, "Bilal Ahmed"},
        {2401003, "Sara Khalid"},
        {2401004, "Hamza Tariq"}
    };
    const long long now = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    for (const DemoStudent& demoStudent : demoStudents) {
        if (findStudent(demoStudent.studentID)) continue;
        StudentRecord student;
        student.studentID = demoStudent.studentID;
        student.name = demoStudent.name;
        student.lastLogin = now;
        students.push_back(student);
    }

    struct DemoLoan {
        int studentID;
        int bookID;
        long long issuedDaysAgo;
        int daysAfterDue;
    };
    static const DemoLoan returnedLoans[] = {
        {2401001, 104, 35, 2},
        {2401002, 202, 24, 0},
        {2401003, 303, 18, 0},
        {2401004, 402, 12, 0}
    };
    const long long dayMs = 24LL * 60LL * 60LL * 1000LL;
    for (const DemoLoan& demoLoan : returnedLoans) {
        const bool alreadyRecorded = std::any_of(
            loanHistory.begin(), loanHistory.end(),
            [&demoLoan](const LoanRecord& loan) {
                return loan.studentID == demoLoan.studentID &&
                       loan.bookID == demoLoan.bookID;
            });
        if (alreadyRecorded) continue;

        const StudentRecord* student = findStudent(demoLoan.studentID);
        if (!student || !bookIndexBST.search(demoLoan.bookID)) continue;
        LoanRecord loan;
        loan.transactionID = nextTransactionID++;
        loan.studentID = demoLoan.studentID;
        loan.studentName = student->name;
        loan.bookID = demoLoan.bookID;
        loan.issueDate = now - demoLoan.issuedDaysAgo * dayMs;
        loan.dueDate = loan.issueDate + 7LL * dayMs;
        loan.returnDate = loan.dueDate + static_cast<long long>(demoLoan.daysAfterDue) * dayMs;
        loan.fine = demoLoan.daysAfterDue * 10;
        loan.returned = true;
        loanHistory.push_back(loan);
    }

    struct DemoActiveLoan {
        int studentID;
        int bookID;
    };
    static const DemoActiveLoan activeLoans[] = {
        {2401001, 1301},
        {2401002, 1303},
        {2401003, 1305},
        {2401004, 1311}
    };
    for (const DemoActiveLoan& demoLoan : activeLoans) {
        const bool alreadyRecorded = std::any_of(
            loanHistory.begin(), loanHistory.end(),
            [&demoLoan](const LoanRecord& loan) {
                return loan.studentID == demoLoan.studentID &&
                       loan.bookID == demoLoan.bookID;
            });
        if (alreadyRecorded) continue;
        const StudentRecord* student = findStudent(demoLoan.studentID);
        const BSTNode* indexed = bookIndexBST.search(demoLoan.bookID);
        if (!student || !indexed || !indexed->isAvailable) continue;
        std::string message;
        if (!issueBook(demoLoan.bookID, student->name, message, false, demoLoan.studentID)) {
            error = message;
            return false;
        }
    }

    struct DemoRequest {
        int studentID;
        int bookID;
    };
    static const DemoRequest demoRequests[] = {
        {2401001, 103},
        {2401002, 204},
        {2401003, 503}
    };
    for (const DemoRequest& demoRequest : demoRequests) {
        const std::string studentID = std::to_string(demoRequest.studentID);
        const std::vector<IssueRequestNode> requests = issueQueue.toVector();
        const bool alreadyQueued = std::any_of(
            requests.begin(), requests.end(),
            [&demoRequest, &studentID](const IssueRequestNode& request) {
                return request.bookID == demoRequest.bookID &&
                       request.studentID == studentID;
            });
        if (alreadyQueued) continue;
        const StudentRecord* student = findStudent(demoRequest.studentID);
        if (!student) continue;
        std::string message;
        if (enqueueIssueRequest(demoRequest.bookID, student->name, studentID, message) < 0) {
            error = message;
            return false;
        }
    }

    if (!saveBooksToFile() || !saveStudents() || !saveLoanHistory() || !saveIssueRequests()) {
        error = "One or more demo data files could not be saved.";
        return false;
    }
    std::ofstream marker(demoSeedMarkerPath);
    if (!marker.is_open()) {
        error = "Could not save the demo data initialization marker.";
        return false;
    }
    marker << "1\n";
    if (!marker) {
        error = "Could not write the demo data initialization marker.";
        return false;
    }
    return true;
}

bool LibraryManager::authenticateStudent(int studentID,
                                         const std::string& name,
                                         StudentRecord& student,
                                         std::string& message) {
    if (studentID <= 0 || name.size() < 2 || name.size() > 60) {
        message = "Enter a valid student ID and a name between 2 and 60 characters.";
        return false;
    }

    StudentRecord* existing = findStudent(studentID);
    if (existing) {
        if (toLower(existing->name) != toLower(name)) {
            message = "This student ID is already registered with a different name.";
            return false;
        }
        existing->lastLogin = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();
        student = *existing;
        if (!saveStudents()) {
            message = "Could not save the student login record.";
            return false;
        }
        message = "Welcome back, " + student.name + ".";
        return true;
    }

    StudentRecord created;
    created.studentID = studentID;
    created.name = name;
    created.lastLogin = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    students.push_back(created);
    if (!saveStudents()) {
        students.pop_back();
        message = "Could not save the student account.";
        return false;
    }
    student = created;
    message = "Student profile created. Welcome, " + student.name + ".";
    return true;
}

bool LibraryManager::addRack(const std::string& rackCode,
                             const std::string& subject,
                             int shelves,
                             int shelfCapacity,
                             std::string& message) {
    if (rackCode.empty() || subject.empty() || rackCode.size() > 20 || subject.size() > 80 ||
        shelves < 1 || shelves > 12 || shelfCapacity < 1 || shelfCapacity > 25) {
        message = "Enter a rack code, subject, 1–12 shelves, and capacity of 1–25.";
        return false;
    }
    for (unsigned char c : rackCode) {
        if (!std::isalnum(c) && c != '-') {
            message = "Rack codes may contain only letters, numbers, and hyphens.";
            return false;
        }
    }
    if (findRack(rackCode) || findRack(subject)) {
        message = "A rack with that code or subject already exists.";
        return false;
    }

    customRacks.push_back(std::make_unique<RackLinkedList>(
        rackCode, subject, rackCode + "Rack", shelves, shelfCapacity, true));
    if (!saveCustomRacks()) {
        customRacks.pop_back();
        message = "Could not save the new rack.";
        return false;
    }
    message = "Created rack " + rackCode + " for " + subject + ".";
    return true;
}

bool LibraryManager::deleteRack(const std::string& rackCode, std::string& message) {
    auto it = std::find_if(customRacks.begin(), customRacks.end(), [&rackCode](const auto& rack) {
        return LibraryManager::toLower(rack->getRackCode()) == LibraryManager::toLower(rackCode);
    });
    if (it == customRacks.end()) {
        message = "Only custom racks can be deleted; built-in subject collections are protected.";
        return false;
    }
    if ((*it)->countBooks() > 0) {
        message = "Move or delete all books from this rack before deleting it.";
        return false;
    }
    std::unique_ptr<RackLinkedList> removed = std::move(*it);
    customRacks.erase(it);
    if (!saveCustomRacks()) {
        customRacks.push_back(std::move(removed));
        message = "Could not save the rack change.";
        return false;
    }
    message = "Deleted rack " + rackCode + ".";
    return true;
}

bool LibraryManager::addBook(int bookID,
                             const std::string& title,
                             const std::string& author,
                             const std::string& subjectOrRack,
                             const std::string& shelfNumber,
                             const std::string& spineColor,
                             std::string& message,
                             bool recordUndo) {
    if (bookID <= 0) {
        message = "Book ID must be a positive integer.";
        return false;
    }
    if (title.empty() || author.empty()) {
        message = "Book title and author are required.";
        return false;
    }

    RackLinkedList* targetRack = findRack(subjectOrRack);
    if (!targetRack) {
        message = "Unknown subject or rack: '" + subjectOrRack + "'.";
        return false;
    }

    // Check global uniqueness across all 12 racks using O(log n) BST lookup
    if (BSTNode* existing = bookIndexBST.search(bookID)) {
        message = "Book ID " + std::to_string(bookID) + " already exists in " +
                  existing->rackCode + " (" + existing->subject + "): \"" + existing->title + "\".";
        return false;
    }

    std::string color = spineColor.empty() ? pickDefaultSpineColor(bookID, targetRack->getSubjectName()) : spineColor;
    BookNode newBook(bookID, title, author, targetRack->getSubjectName(), shelfNumber, true, "", "", color);

    std::string err;
    if (!targetRack->insertBook(newBook, err)) {
        message = err;
        return false;
    }

    bookIndexBST.insert(bookID, title, author, targetRack->getSubjectName(),
                        targetRack->getRackCode(), shelfNumber, true);
    saveBooksToFile();

    BookRecord afterRec = BookRecord::fromNode(targetRack->searchByID(bookID),
                                               targetRack->getRackCode(),
                                               targetRack->getListVariableName());

    if (recordUndo) {
        activityStack.push(
            OperationType::ADD_BOOK,
            "ADD_BOOK",
            "Inserted #" + std::to_string(bookID) + " \"" + title + "\" into " +
            targetRack->getListVariableName() + " (" + shelfNumber + ").",
            currentTimestamp(),
            true,
            BookRecord(),
            afterRec
        );
    }

    message = "Book \"" + title + "\" (ID #" + std::to_string(bookID) + ") added to " +
              targetRack->getRackCode() + " – " + targetRack->getSubjectName() + " (" + shelfNumber + ").";
    return true;
}

bool LibraryManager::deleteBook(int bookID, std::string& message, bool recordUndo) {
    BSTNode* indexed = bookIndexBST.search(bookID);
    if (!indexed) {
        message = "Book ID #" + std::to_string(bookID) + " was not found in the library.";
        return false;
    }

    RackLinkedList* rack = findRack(indexed->subject);
    if (!rack) {
        message = "Internal error: Rack for subject '" + indexed->subject + "' not found.";
        return false;
    }

    BookRecord snapshot;
    if (!rack->deleteBook(bookID, &snapshot)) {
        message = "Failed to delete node #" + std::to_string(bookID) + " from " + rack->getListVariableName() + ".";
        return false;
    }

    bookIndexBST.remove(bookID);
    saveBooksToFile();

    if (recordUndo) {
        activityStack.push(
            OperationType::DELETE_BOOK,
            "DELETE_BOOK",
            "Removed node #" + std::to_string(bookID) + " \"" + snapshot.title + "\" from " +
            rack->getListVariableName() + ".",
            currentTimestamp(),
            true,
            snapshot,
            BookRecord()
        );
    }

    message = "Deleted \"" + snapshot.title + "\" (ID #" + std::to_string(bookID) + ") from " +
              rack->getListVariableName() + ".";
    return true;
}

bool LibraryManager::updateBook(int bookID,
                                const std::string& title,
                                const std::string& author,
                                const std::string& newSubjectOrRack,
                                const std::string& newShelfNumber,
                                const std::string& newSpineColor,
                                std::string& message) {
    BSTNode* indexed = bookIndexBST.search(bookID);
    if (!indexed) {
        message = "Book ID #" + std::to_string(bookID) + " not found.";
        return false;
    }

    RackLinkedList* currentRack = findRack(indexed->subject);
    if (!currentRack) {
        message = "Source rack not found.";
        return false;
    }

    BookNode* existingNode = currentRack->searchByID(bookID);
    if (!existingNode) {
        message = "Book node missing from linked list.";
        return false;
    }

    BookRecord beforeRec = BookRecord::fromNode(existingNode, currentRack->getRackCode(), currentRack->getListVariableName());
    RackLinkedList* targetRack = newSubjectOrRack.empty() ? currentRack : findRack(newSubjectOrRack);
    if (!targetRack) {
        message = "Target rack/subject '" + newSubjectOrRack + "' is invalid.";
        return false;
    }

    std::string finalTitle = title.empty() ? beforeRec.title : title;
    std::string finalAuthor = author.empty() ? beforeRec.author : author;
    std::string finalShelf = newShelfNumber.empty() ? beforeRec.shelfNumber : newShelfNumber;
    std::string finalColor = newSpineColor.empty() ? beforeRec.spineColor : newSpineColor;

    if (targetRack == currentRack) {
        std::string err;
        if (!currentRack->updateBookDetails(bookID, finalTitle, finalAuthor, finalShelf, finalColor, err)) {
            message = err;
            return false;
        }
        bookIndexBST.updateMetadata(bookID, finalTitle, finalAuthor, finalShelf, existingNode->isAvailable);
    } else {
        // Move node between independent Rack Linked Lists
        BookNode moved(bookID, finalTitle, finalAuthor, targetRack->getSubjectName(), finalShelf,
                       beforeRec.isAvailable, beforeRec.issuedTo, beforeRec.issueDate, finalColor);
        std::string err;
        if (!targetRack->insertBook(moved, err)) {
            message = err;
            return false;
        }
        currentRack->deleteBook(bookID, nullptr);
        bookIndexBST.remove(bookID);
        bookIndexBST.insert(bookID, finalTitle, finalAuthor, targetRack->getSubjectName(),
                            targetRack->getRackCode(), finalShelf, beforeRec.isAvailable);
    }

    saveBooksToFile();
    BookRecord afterRec = BookRecord::fromNode(targetRack->searchByID(bookID), targetRack->getRackCode(), targetRack->getListVariableName());

    activityStack.push(
        OperationType::UPDATE_BOOK,
        "UPDATE_BOOK",
        "Updated #" + std::to_string(bookID) + " \"" + finalTitle + "\" (" + targetRack->getRackCode() + ", " + finalShelf + ").",
        currentTimestamp(),
        true,
        beforeRec,
        afterRec
    );

    message = "Updated book #" + std::to_string(bookID) + " \"" + finalTitle + "\".";
    return true;
}

bool LibraryManager::issueBook(int bookID,
                               const std::string& borrowerName,
                               std::string& message,
                               bool recordUndo,
                               int studentID) {
    if (borrowerName.empty()) {
        message = "Borrower name or Student ID is required to issue a book.";
        return false;
    }

    BSTNode* indexed = bookIndexBST.search(bookID);
    if (!indexed) {
        message = "Book ID #" + std::to_string(bookID) + " does not exist.";
        return false;
    }

    RackLinkedList* rack = findRack(indexed->subject);
    BookNode* node = rack ? rack->searchByID(bookID) : nullptr;
    if (!node) {
        message = "Book node not found in linked list.";
        return false;
    }

    if (!node->isAvailable) {
        message = "\"" + node->title + "\" (ID #" + std::to_string(bookID) + ") is already issued to " +
                  (node->issuedTo.empty() ? "a borrower" : node->issuedTo) + ".";
        return false;
    }
    StudentRecord* student = studentID > 0 ? findStudent(studentID) : nullptr;
    if (studentID > 0 && !student) {
        message = "Student account was not found.";
        return false;
    }
    if (studentID > 0 && activeLoanCount(studentID) >= 3) {
        message = "This student has reached the maximum limit of 3 active loans.";
        return false;
    }

    BookRecord beforeRec = BookRecord::fromNode(node, rack->getRackCode(), rack->getListVariableName());

    const long long issueEpoch = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    node->isAvailable = false;
    node->issuedTo = student ? student->name + " (#" + std::to_string(studentID) + ")" : borrowerName;
    node->issueDate = currentTimestamp();

    bookIndexBST.updateMetadata(bookID, node->title, node->author, node->shelfNumber, false);
    saveBooksToFile();
    if (student) {
        LoanRecord loan;
        loan.transactionID = nextTransactionID++;
        loan.studentID = studentID;
        loan.studentName = student->name;
        loan.bookID = bookID;
        loan.issueDate = issueEpoch;
        loan.dueDate = issueEpoch + 7LL * 24LL * 60LL * 60LL * 1000LL;
        loanHistory.push_back(loan);
        if (!saveLoanHistory()) {
            loanHistory.pop_back();
            --nextTransactionID;
            node->isAvailable = true;
            node->issuedTo.clear();
            node->issueDate.clear();
            bookIndexBST.updateMetadata(bookID, node->title, node->author, node->shelfNumber, true);
            saveBooksToFile();
            message = "Could not save the borrowing record; the book was not issued.";
            return false;
        }
    }

    BookRecord afterRec = BookRecord::fromNode(node, rack->getRackCode(), rack->getListVariableName());
    if (recordUndo) {
        activityStack.push(
            OperationType::ISSUE_BOOK,
            "ISSUE_BOOK",
            "Issued #" + std::to_string(bookID) + " \"" + node->title + "\" to " + borrowerName + ".",
            currentTimestamp(),
            true,
            beforeRec,
            afterRec
        );
    }

    message = "Issued \"" + node->title + "\" (ID #" + std::to_string(bookID) + ") to " + borrowerName + ".";
    return true;
}

bool LibraryManager::returnBook(int bookID,
                                std::string& message,
                                bool recordUndo,
                                int studentID) {
    BSTNode* indexed = bookIndexBST.search(bookID);
    if (!indexed) {
        message = "Book ID #" + std::to_string(bookID) + " does not exist.";
        return false;
    }

    RackLinkedList* rack = findRack(indexed->subject);
    BookNode* node = rack ? rack->searchByID(bookID) : nullptr;
    if (!node) {
        message = "Book node not found in linked list.";
        return false;
    }

    if (node->isAvailable) {
        message = "\"" + node->title + "\" (ID #" + std::to_string(bookID) + ") is already marked Available on " + node->shelfNumber + ".";
        return false;
    }
    if (studentID > 0) {
        const bool hasActiveLoan = std::any_of(loanHistory.begin(), loanHistory.end(),
            [bookID, studentID](const LoanRecord& loan) {
                return loan.bookID == bookID && loan.studentID == studentID && !loan.returned;
            });
        if (!hasActiveLoan) {
            message = "This book is not currently issued to your student account.";
            return false;
        }
    }

    const long long returnEpoch = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    if (!finishLoan(bookID, returnEpoch, studentID)) {
        message = "Could not save the return record; the book remains issued.";
        return false;
    }

    BookRecord beforeRec = BookRecord::fromNode(node, rack->getRackCode(), rack->getListVariableName());
    std::string prevBorrower = node->issuedTo;

    node->isAvailable = true;
    node->issuedTo.clear();
    node->issueDate.clear();

    bookIndexBST.updateMetadata(bookID, node->title, node->author, node->shelfNumber, true);
    saveBooksToFile();

    BookRecord afterRec = BookRecord::fromNode(node, rack->getRackCode(), rack->getListVariableName());
    if (recordUndo) {
        activityStack.push(
            OperationType::RETURN_BOOK,
            "RETURN_BOOK",
            "Returned #" + std::to_string(bookID) + " \"" + node->title + "\" from " + prevBorrower + ".",
            currentTimestamp(),
            true,
            beforeRec,
            afterRec
        );
    }

    message = "Returned \"" + node->title + "\" (ID #" + std::to_string(bookID) + "). Status is now Available on " + node->shelfNumber + ".";
    return true;
}

int LibraryManager::enqueueIssueRequest(int bookID,
                                        const std::string& studentName,
                                        const std::string& studentID,
                                        std::string& message) {
    if (studentName.empty()) {
        message = "Student name is required for issue request.";
        return -1;
    }
    BSTNode* indexed = bookIndexBST.search(bookID);
    if (!indexed) {
        message = "Book ID #" + std::to_string(bookID) + " not found.";
        return -1;
    }

    const std::vector<IssueRequestNode> previousRequests = issueQueue.toVector();
    for (const IssueRequestNode& request : previousRequests) {
        if (request.bookID == bookID && request.studentID == studentID) {
            message = "You already have a pending request for this book.";
            return -1;
        }
    }
    int reqId = issueQueue.enqueue(bookID, indexed->title, indexed->subject,
                                   studentName, studentID, currentTimestamp());
    if (!saveIssueRequests()) {
        issueQueue.restore(previousRequests);
        message = "Could not save the issue request.";
        return -1;
    }
    activityStack.push(
        OperationType::ENQUEUE_REQUEST,
        "QUEUE_ENQUEUE",
        "Queued FIFO request #" + std::to_string(reqId) + " for \"" + indexed->title + "\" by " + studentName + ".",
        currentTimestamp(),
        false
    );
    message = "Added issue request #" + std::to_string(reqId) + " to FIFO queue for \"" + indexed->title + "\".";
    return reqId;
}

bool LibraryManager::resolveIssueRequest(int requestID, bool accept, std::string& message) {
    const std::vector<IssueRequestNode> previousRequests = issueQueue.toVector();
    auto requestIt = std::find_if(previousRequests.begin(), previousRequests.end(),
        [requestID](const IssueRequestNode& request) {
            return request.requestID == requestID;
        });
    if (requestIt == previousRequests.end()) {
        message = "Issue request #" + std::to_string(requestID) + " was not found.";
        return false;
    }

    const IssueRequestNode request = *requestIt;
    StudentRecord* student = nullptr;
    if (accept) {
        int studentID = 0;
        try {
            studentID = std::stoi(request.studentID);
        } catch (const std::exception&) {
            message = "This request is not linked to a valid student account.";
            return false;
        }
        student = findStudent(studentID);
        if (!student) {
            message = "This request is not linked to an active student account.";
            return false;
        }
        if (activeLoanCount(studentID) >= 3) {
            message = "This student has reached the maximum limit of 3 active loans.";
            return false;
        }
        BSTNode* indexed = bookIndexBST.search(request.bookID);
        if (!indexed || !indexed->isAvailable) {
            message = "The requested book is not available; the request remains pending.";
            return false;
        }
    }

    IssueRequestNode removed(0, 0, "", "", "", "", "");
    if (!issueQueue.dequeueByRequestID(requestID, removed)) {
        message = "Issue request #" + std::to_string(requestID) + " was not found.";
        return false;
    }
    if (!saveIssueRequests()) {
        issueQueue.restore(previousRequests);
        message = "Could not save the request decision; the request remains pending.";
        return false;
    }

    if (accept) {
        std::string issueMessage;
        if (!issueBook(request.bookID, student->name, issueMessage, true, student->studentID)) {
            issueQueue.restore(previousRequests);
            if (!saveIssueRequests()) {
                message = issueMessage + " The request could not be restored to the pending queue.";
            } else {
                message = issueMessage + " The request remains pending.";
            }
            return false;
        }
        message = "Accepted request #" + std::to_string(requestID) + ". " + issueMessage;
        return true;
    }

    activityStack.push(
        OperationType::PROCESS_REQUEST,
        "REQUEST_REJECTED",
        "Rejected request #" + std::to_string(requestID) + " for \"" + request.bookTitle +
            "\" from " + request.studentName + ".",
        currentTimestamp(),
        false
    );
    message = "Rejected request #" + std::to_string(requestID) + " for \"" + request.bookTitle + "\".";
    return true;
}

bool LibraryManager::processNextIssueRequest(std::string& message) {
    const IssueRequestNode* next = issueQueue.peek();
    if (!next) {
        message = "Issue Request Queue is empty.";
        return false;
    }
    return resolveIssueRequest(next->requestID, true, message);
}

bool LibraryManager::undoLastOperation(std::string& message) {
    if (activityStack.isEmpty()) {
        message = "Operation stack is empty; nothing to undo.";
        return false;
    }

    OperationNode topOp(0, OperationType::CONFIG_UPDATE, "", "", "", false, BookRecord(), BookRecord());
    if (!activityStack.peek() || !activityStack.peek()->undoable) {
        message = "The latest stack entry (" + (activityStack.peek() ? activityStack.peek()->typeLabel : "NONE") +
                  ") is a non-reversible system log entry.";
        return false;
    }

    activityStack.pop(topOp);
    std::string dummyMsg;

    switch (topOp.type) {
        case OperationType::ADD_BOOK: {
            if (deleteBook(topOp.afterState.bookID, dummyMsg, false)) {
                message = "Undo ADD_BOOK: Removed #" + std::to_string(topOp.afterState.bookID) +
                          " \"" + topOp.afterState.title + "\".";
                return true;
            }
            message = "Undo failed: " + dummyMsg;
            return false;
        }
        case OperationType::DELETE_BOOK: {
            RackLinkedList* r = findRack(topOp.beforeState.subject);
            if (!r) {
                message = "Undo failed: original rack not found.";
                return false;
            }
            BookNode node(topOp.beforeState.bookID, topOp.beforeState.title, topOp.beforeState.author,
                          r->getSubjectName(), topOp.beforeState.shelfNumber, topOp.beforeState.isAvailable,
                          topOp.beforeState.issuedTo, topOp.beforeState.issueDate, topOp.beforeState.spineColor);
            if (r->insertBook(node, dummyMsg)) {
                bookIndexBST.insert(node.bookID, node.title, node.author, r->getSubjectName(),
                                    r->getRackCode(), node.shelfNumber, node.isAvailable);
                saveBooksToFile();
                message = "Undo DELETE_BOOK: Restored #" + std::to_string(node.bookID) + " \"" + node.title + "\".";
                return true;
            }
            message = "Undo failed: " + dummyMsg;
            return false;
        }
        case OperationType::UPDATE_BOOK: {
            // Remove afterState and restore beforeState cleanly across racks if moved
            RackLinkedList* afterRack = findRack(topOp.afterState.subject);
            RackLinkedList* beforeRack = findRack(topOp.beforeState.subject);
            if (afterRack) afterRack->deleteBook(topOp.afterState.bookID, nullptr);
            bookIndexBST.remove(topOp.afterState.bookID);
            if (beforeRack) {
                BookNode node(topOp.beforeState.bookID, topOp.beforeState.title, topOp.beforeState.author,
                              beforeRack->getSubjectName(), topOp.beforeState.shelfNumber,
                              topOp.beforeState.isAvailable, topOp.beforeState.issuedTo,
                              topOp.beforeState.issueDate, topOp.beforeState.spineColor);
                beforeRack->insertBook(node, dummyMsg);
                bookIndexBST.insert(node.bookID, node.title, node.author, beforeRack->getSubjectName(),
                                    beforeRack->getRackCode(), node.shelfNumber, node.isAvailable);
            }
            saveBooksToFile();
            message = "Undo UPDATE_BOOK: Reverted #" + std::to_string(topOp.beforeState.bookID) +
                      " \"" + topOp.beforeState.title + "\".";
            return true;
        }
        case OperationType::ISSUE_BOOK: {
            if (returnBook(topOp.afterState.bookID, dummyMsg, false)) {
                message = "Undo ISSUE_BOOK: Reverted #" + std::to_string(topOp.afterState.bookID) + " back to Available.";
                return true;
            }
            message = "Undo failed: " + dummyMsg;
            return false;
        }
        case OperationType::RETURN_BOOK: {
            if (issueBook(topOp.beforeState.bookID, topOp.beforeState.issuedTo, dummyMsg, false)) {
                message = "Undo RETURN_BOOK: Restored issued status for #" + std::to_string(topOp.beforeState.bookID) + ".";
                return true;
            }
            message = "Undo failed: " + dummyMsg;
            return false;
        }
        default:
            message = "Operation cannot be undone.";
            return false;
    }
}

std::vector<BookRecord> LibraryManager::getAllBooksSorted(const std::string& subjectFilter,
                                                          const std::string& sortBy,
                                                          const std::string& sortOrder) const {
    std::vector<BookRecord> results;
    if (!subjectFilter.empty() && toLower(subjectFilter) != "all") {
        const RackLinkedList* rack = findRackConst(subjectFilter);
        if (rack) results = rack->getAllBooks();
    } else {
        for (const RackLinkedList* rack : getAllRackPtrsConst()) {
            std::vector<BookRecord> rBooks = rack->getAllBooks();
            results.insert(results.end(), rBooks.begin(), rBooks.end());
        }
    }

    bool asc = (toLower(sortOrder) != "desc");
    if (toLower(sortBy) == "title") {
        LibrarySorter::mergeSort(results, LibrarySorter::SortField::TITLE, asc);
    } else if (toLower(sortBy) == "id" || toLower(sortBy) == "bookid") {
        LibrarySorter::mergeSort(results, LibrarySorter::SortField::BOOK_ID, asc);
    }
    return results;
}

std::vector<BookRecord> LibraryManager::searchBooks(const std::string& query,
                                                    const std::string& mode,
                                                    const std::string& subjectFilter,
                                                    const std::string& sortBy,
                                                    const std::string& sortOrder) const {
    std::vector<BookRecord> results;
    std::string qLower = toLower(query);
    std::string mLower = toLower(mode);

    // If searching strictly by exact Book ID, leverage our O(log n) Binary Search Tree!
    if (mLower == "id" && !query.empty()) {
        try {
            int targetId = std::stoi(query);
            BSTNode* found = bookIndexBST.search(targetId);
            if (found) {
                const RackLinkedList* r = findRackConst(found->subject);
                const BookNode* bn = r ? r->searchByID(targetId) : nullptr;
                if (bn && (subjectFilter.empty() || toLower(subjectFilter) == "all" ||
                           toLower(r->getSubjectName()) == toLower(subjectFilter) ||
                           toLower(r->getRackCode()) == toLower(subjectFilter))) {
                    results.push_back(BookRecord::fromNode(bn, r->getRackCode(), r->getListVariableName()));
                }
            }
            return results;
        } catch (...) {
            // Fall through to substring check if non-numeric
        }
    }

    for (const RackLinkedList* rack : getAllRackPtrsConst()) {
        if (!subjectFilter.empty() && toLower(subjectFilter) != "all") {
            const RackLinkedList* filterRack = findRackConst(subjectFilter);
            if (filterRack && filterRack != rack) continue;
        }

        for (const BookRecord& b : rack->getAllBooks()) {
            if (qLower.empty()) {
                results.push_back(b);
                continue;
            }
            bool match = false;
            if (mLower == "title") {
                match = (toLower(b.title).find(qLower) != std::string::npos);
            } else if (mLower == "author") {
                match = (toLower(b.author).find(qLower) != std::string::npos);
            } else if (mLower == "id") {
                match = (std::to_string(b.bookID).find(qLower) != std::string::npos);
            } else {
                // "all" mode searches title, author, subject, and book ID
                match = (toLower(b.title).find(qLower) != std::string::npos) ||
                        (toLower(b.author).find(qLower) != std::string::npos) ||
                        (toLower(b.subject).find(qLower) != std::string::npos) ||
                        (std::to_string(b.bookID).find(qLower) != std::string::npos);
            }
            if (match) results.push_back(b);
        }
    }

    bool asc = (toLower(sortOrder) != "desc");
    if (toLower(sortBy) == "title") {
        LibrarySorter::mergeSort(results, LibrarySorter::SortField::TITLE, asc);
    } else if (toLower(sortBy) == "id" || toLower(sortBy) == "bookid") {
        LibrarySorter::mergeSort(results, LibrarySorter::SortField::BOOK_ID, asc);
    }
    return results;
}

bool LibraryManager::updateSettings(int shelvesPerRack, int shelfCapacity, std::string& message) {
    if (shelvesPerRack < 1 || shelvesPerRack > 12) {
        message = "Shelves per rack must be between 1 and 12.";
        return false;
    }
    if (shelfCapacity < 1 || shelfCapacity > 25) {
        message = "Capacity per shelf must be between 1 and 25.";
        return false;
    }

    // Validate against currently placed books so no physical book becomes orphaned
    for (const RackLinkedList* rack : getAllRackPtrsConst()) {
        int maxShelfUsed = rack->getHighestOccupiedShelfIndex();
        if (shelvesPerRack < maxShelfUsed) {
            message = "Cannot reduce shelves to " + std::to_string(shelvesPerRack) + ": " +
                      rack->getRackCode() + " (" + rack->getSubjectName() + ") has books on Shelf " +
                      std::to_string(maxShelfUsed) + ".";
            return false;
        }
        int maxOnShelf = rack->getMaxBooksOnAnyShelf();
        if (shelfCapacity < maxOnShelf) {
            message = "Cannot reduce shelf capacity to " + std::to_string(shelfCapacity) + ": " +
                      rack->getRackCode() + " (" + rack->getSubjectName() + ") currently has " +
                      std::to_string(maxOnShelf) + " books on a single shelf.";
            return false;
        }
    }

    config.shelvesPerRack = shelvesPerRack;
    config.shelfCapacity = shelfCapacity;
    for (RackLinkedList* rack : getAllRackPtrs()) {
        rack->setGeometry(shelvesPerRack, shelfCapacity);
    }
    if (!saveConfig()) {
        message = "Geometry was applied, but the configuration file could not be saved.";
        return false;
    }
    if (!saveCustomRacks()) {
        message = "Geometry was applied, but custom rack settings could not be saved.";
        return false;
    }

    activityStack.push(
        OperationType::CONFIG_UPDATE,
        "CONFIG_UPDATE",
        "Updated rack geometry to " + std::to_string(shelvesPerRack) + " shelves/rack x " +
        std::to_string(shelfCapacity) + " books/shelf (" + std::to_string(config.rackCapacity()) + " per rack).",
        currentTimestamp(),
        false
    );

    message = "Updated configuration: " + std::to_string(shelvesPerRack) + " shelves x " +
              std::to_string(shelfCapacity) + " books per shelf (" +
              std::to_string(config.rackCapacity()) + " capacity per rack).";
    return true;
}

bool LibraryManager::resetToSampleData(std::string& message) {
    issueQueue.clear();
    loanHistory.clear();
    nextTransactionID = 1;
    if (!loadBooksFromFile(sampleDbPath)) {
        seedBuiltInSampleData();
    }
    const bool booksSaved = saveBooksToFile();
    const bool loansSaved = saveLoanHistory();
    const bool requestsSaved = saveIssueRequests();
    if (!booksSaved || !loansSaved || !requestsSaved) {
        message = "Sample catalog was loaded, but one or more data files could not be saved.";
        return false;
    }
    activityStack.push(
        OperationType::CONFIG_UPDATE,
        "RESET_DATA",
        "Reset all 12 subject collections to the initial university catalog.",
        currentTimestamp(),
        false
    );
    message = "Library catalog reset to initial university sample dataset.";
    return true;
}

static std::string serializeBookList(const std::vector<BookRecord>& books, bool includeBorrowers = false) {
    std::ostringstream out;
    out << "[";
    for (size_t i = 0; i < books.size(); ++i) {
        const BookRecord& b = books[i];
        if (i > 0) out << ",";
        out << "{";
        out << "\"bookID\":" << b.bookID << ",";
        out << "\"title\":" << JsonHelper::quote(b.title) << ",";
        out << "\"author\":" << JsonHelper::quote(b.author) << ",";
        out << "\"subject\":" << JsonHelper::quote(b.subject) << ",";
        out << "\"rackCode\":" << JsonHelper::quote(b.rackCode) << ",";
        out << "\"rackName\":" << JsonHelper::quote(b.rackName) << ",";
        out << "\"shelfNumber\":" << JsonHelper::quote(b.shelfNumber) << ",";
        out << "\"isAvailable\":" << (b.isAvailable ? "true" : "false") << ",";
        if (includeBorrowers) out << "\"issuedTo\":" << JsonHelper::quote(b.issuedTo) << ",";
        out << "\"issueDate\":" << JsonHelper::quote(b.issueDate) << ",";
        out << "\"spineColor\":" << JsonHelper::quote(b.spineColor);
        out << "}";
    }
    out << "]";
    return out.str();
}

std::string LibraryManager::getDashboardJson() const {
    auto racks = getAllRackPtrsConst();
    int totalRacks = static_cast<int>(racks.size());
    int totalShelves = totalRacks * config.shelvesPerRack;
    int totalCapacity = 0;
    int totalBooks = 0;
    int availableBooks = 0;
    int issuedBooks = 0;

    for (const RackLinkedList* r : racks) {
        totalCapacity += r->getTotalCapacity();
        totalBooks += r->countBooks();
        availableBooks += r->countAvailableBooks();
        issuedBooks += r->countIssuedBooks();
    }
    int remainingSpace = totalCapacity - totalBooks;
    if (remainingSpace < 0) remainingSpace = 0;
    double occPct = totalCapacity > 0 ? (totalBooks * 100.0 / totalCapacity) : 0.0;
    const auto isSampleStudent = [](int studentID) {
        return studentID >= 2401001 && studentID <= 2401004;
    };
    const int sampleStudentCount = static_cast<int>(std::count_if(
        students.begin(), students.end(),
        [&isSampleStudent](const StudentRecord& student) {
            return isSampleStudent(student.studentID);
        }));
    int sampleBookCount = 0;
    for (int bookID = 1301; bookID <= 1312; ++bookID) {
        if (bookIndexBST.search(bookID)) ++sampleBookCount;
    }
    const int sampleLoanCount = static_cast<int>(std::count_if(
        loanHistory.begin(), loanHistory.end(),
        [&isSampleStudent](const LoanRecord& loan) {
            return isSampleStudent(loan.studentID);
        }));
    const std::vector<IssueRequestNode> requests = issueQueue.toVector();
    const int sampleRequestCount = static_cast<int>(std::count_if(
        requests.begin(), requests.end(),
        [](const IssueRequestNode& request) {
            return request.studentID == "2401001" ||
                   request.studentID == "2401002" ||
                   request.studentID == "2401003" ||
                   request.studentID == "2401004";
        }));

    std::ostringstream out;
    out << "{";
    out << "\"libraryName\":\"Smart Library\",";
    out << "\"totalRacks\":" << totalRacks << ",";
    out << "\"totalShelves\":" << totalShelves << ",";
    out << "\"shelvesPerRack\":" << config.shelvesPerRack << ",";
    out << "\"shelfCapacity\":" << config.shelfCapacity << ",";
    out << "\"totalBooks\":" << totalBooks << ",";
    out << "\"availableBooks\":" << availableBooks << ",";
    out << "\"issuedBooks\":" << issuedBooks << ",";
    out << "\"totalCapacity\":" << totalCapacity << ",";
    out << "\"occupiedSpaces\":" << totalBooks << ",";
    out << "\"remainingSpaces\":" << remainingSpace << ",";
    out << "\"occupancyPercent\":" << std::fixed << std::setprecision(1) << occPct << ",";
    out << "\"pendingRequests\":" << issueQueue.size() << ",";
    out << "\"sampleData\":{"
        << "\"students\":" << sampleStudentCount << ","
        << "\"books\":" << sampleBookCount << ","
        << "\"loans\":" << sampleLoanCount << ","
        << "\"requests\":" << sampleRequestCount
        << "},";
    out << "\"bstSize\":" << bookIndexBST.size() << ",";
    out << "\"racks\":[";
    for (size_t i = 0; i < racks.size(); ++i) {
        if (i > 0) out << ",";
        out << racks[i]->toJson(false);
    }
    out << "],";
    out << "\"recentActivities\":" << activityStack.toJson(12);
    out << "}";
    return out.str();
}

std::string LibraryManager::getAllRacksJson(bool includeNodes) const {
    auto racks = getAllRackPtrsConst();
    std::ostringstream out;
    out << "{\"racks\":[";
    for (size_t i = 0; i < racks.size(); ++i) {
        if (i > 0) out << ",";
        out << racks[i]->toJson(includeNodes);
    }
    out << "]}";
    return out.str();
}

std::string LibraryManager::getSingleRackJson(const std::string& rackIdentifier,
                                              const std::string& sortBy,
                                              const std::string& sortOrder) const {
    const RackLinkedList* rack = findRackConst(rackIdentifier);
    if (!rack) {
        return "{\"error\":\"Rack not found\"}";
    }
    std::ostringstream out;
    out << "{";
    out << "\"rack\":" << rack->toJson(true) << ",";
    out << "\"linkedListChain\":" << rack->toLinkedListChainJson() << ",";
    std::vector<BookRecord> sorted = getAllBooksSorted(rack->getSubjectName(), sortBy, sortOrder);
    out << "\"sortedBooks\":" << serializeBookList(sorted);
    out << "}";
    return out.str();
}

std::string LibraryManager::getBooksJson(const std::string& subjectFilter,
                                         const std::string& sortBy,
                                         const std::string& sortOrder) const {
    std::vector<BookRecord> books = getAllBooksSorted(subjectFilter, sortBy, sortOrder);
    std::ostringstream out;
    out << "{";
    out << "\"count\":" << books.size() << ",";
    out << "\"sortBy\":" << JsonHelper::quote(sortBy.empty() ? "insertion" : sortBy) << ",";
    out << "\"sortOrder\":" << JsonHelper::quote(sortOrder.empty() ? "asc" : sortOrder) << ",";
    out << "\"books\":" << serializeBookList(books);
    out << "}";
    return out.str();
}

std::string LibraryManager::getSearchJson(const std::string& query,
                                          const std::string& mode,
                                          const std::string& subjectFilter,
                                          const std::string& sortBy,
                                          const std::string& sortOrder) const {
    std::vector<BookRecord> matches = searchBooks(query, mode, subjectFilter, sortBy, sortOrder);
    std::vector<int> bstTrace;
    bool usedBst = false;
    if (toLower(mode) == "id" && !query.empty()) {
        try {
            int id = std::stoi(query);
            bookIndexBST.searchWithTrace(id, bstTrace);
            usedBst = true;
        } catch (...) {}
    }

    std::ostringstream out;
    out << "{";
    out << "\"query\":" << JsonHelper::quote(query) << ",";
    out << "\"mode\":" << JsonHelper::quote(mode.empty() ? "all" : mode) << ",";
    out << "\"usedBST\":" << (usedBst ? "true" : "false") << ",";
    out << "\"bstTrace\":[";
    for (size_t i = 0; i < bstTrace.size(); ++i) {
        if (i > 0) out << ",";
        out << bstTrace[i];
    }
    out << "],";
    out << "\"count\":" << matches.size() << ",";
    out << "\"results\":" << serializeBookList(matches);
    out << "}";
    return out.str();
}

std::string LibraryManager::getCirculationJson() const {
    std::vector<BookRecord> all = getAllBooksSorted("all", "id", "asc");
    std::vector<BookRecord> issued;
    std::vector<BookRecord> available;
    for (const BookRecord& b : all) {
        if (b.isAvailable) available.push_back(b);
        else issued.push_back(b);
    }

    std::ostringstream out;
    out << "{";
    out << "\"issuedCount\":" << issued.size() << ",";
    out << "\"availableCount\":" << available.size() << ",";
    out << "\"issuedBooks\":" << serializeBookList(issued, true) << ",";
    out << "\"availableBooks\":" << serializeBookList(available, true) << ",";
    out << "\"issueQueue\":" << issueQueue.toJson() << ",";
    out << "\"recentStack\":" << activityStack.toJson(15);
    out << "}";
    return out.str();
}

std::string LibraryManager::getStudentDashboardJson(int studentID) const {
    const StudentRecord* student = findStudent(studentID);
    if (!student) return "{\"error\":\"Student account not found\"}";

    int totalBorrows = 0;
    int overdueLoans = 0;
    int outstandingFines = 0;
    const long long now = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    for (const LoanRecord& loan : loanHistory) {
        if (loan.studentID != studentID) continue;
        ++totalBorrows;
        if (!loan.returned && now > loan.dueDate) {
            ++overdueLoans;
            const long long dayMs = 24LL * 60LL * 60LL * 1000LL;
            const long long overdueDays = (now - loan.dueDate) / dayMs;
            outstandingFines += static_cast<int>(overdueDays * 10);
        } else {
            outstandingFines += loan.fine;
        }
    }

    std::ostringstream out;
    out << "{"
        << "\"studentID\":" << student->studentID << ","
        << "\"studentName\":" << JsonHelper::quote(student->name) << ","
        << "\"activeLoans\":" << activeLoanCount(studentID) << ","
        << "\"totalBorrows\":" << totalBorrows << ","
        << "\"overdueLoans\":" << overdueLoans << ","
        << "\"fines\":" << outstandingFines
        << "}";
    return out.str();
}

std::string LibraryManager::getStudentLoansJson(int studentID, bool includeReturned) const {
    std::ostringstream out;
    out << "{\"loans\":[";
    bool first = true;
    const long long now = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    for (auto it = loanHistory.rbegin(); it != loanHistory.rend(); ++it) {
        const LoanRecord& loan = *it;
        if (loan.studentID != studentID || (!includeReturned && loan.returned)) continue;
        if (!first) out << ",";
        first = false;
        const BSTNode* indexed = bookIndexBST.search(loan.bookID);
        const long long overdueDays = !loan.returned && now > loan.dueDate
            ? (now - loan.dueDate) / (24LL * 60LL * 60LL * 1000LL)
            : 0;
        const int fine = loan.returned ? loan.fine : static_cast<int>(overdueDays * 10);
        out << "{"
            << "\"transactionID\":" << loan.transactionID << ","
            << "\"studentID\":" << loan.studentID << ","
            << "\"studentName\":" << JsonHelper::quote(loan.studentName) << ","
            << "\"bookID\":" << loan.bookID << ","
            << "\"title\":" << JsonHelper::quote(indexed ? indexed->title : "Book #" + std::to_string(loan.bookID)) << ","
            << "\"subject\":" << JsonHelper::quote(indexed ? indexed->subject : "") << ","
            << "\"rackCode\":" << JsonHelper::quote(indexed ? indexed->rackCode : "") << ","
            << "\"shelfNumber\":" << JsonHelper::quote(indexed ? indexed->shelfNumber : "") << ","
            << "\"issueDate\":" << loan.issueDate << ","
            << "\"dueDate\":" << loan.dueDate << ","
            << "\"returnDate\":" << loan.returnDate << ","
            << "\"fine\":" << fine << ","
            << "\"returned\":" << (loan.returned ? "true" : "false") << ","
            << "\"overdue\":" << (!loan.returned && now > loan.dueDate ? "true" : "false")
            << "}";
    }
    out << "]}";
    return out.str();
}

std::string LibraryManager::getStudentRequestsJson(int studentID) const {
    std::ostringstream out;
    out << "{\"requests\":[";
    bool first = true;
    int position = 0;
    for (const IssueRequestNode& request : issueQueue.toVector()) {
        ++position;
        if (request.studentID != std::to_string(studentID)) continue;
        if (!first) out << ",";
        first = false;
        out << "{"
            << "\"requestID\":" << request.requestID << ","
            << "\"bookID\":" << request.bookID << ","
            << "\"title\":" << JsonHelper::quote(request.bookTitle) << ","
            << "\"subject\":" << JsonHelper::quote(request.subject) << ","
            << "\"position\":" << position << ","
            << "\"requestedAt\":" << JsonHelper::quote(request.requestedAt)
            << "}";
    }
    out << "]}";
    return out.str();
}

std::string LibraryManager::getStudentsJson() const {
    std::ostringstream out;
    out << "{\"students\":[";
    for (size_t i = 0; i < students.size(); ++i) {
        if (i > 0) out << ",";
        const StudentRecord& student = students[i];
        const int active = activeLoanCount(student.studentID);
        const int total = static_cast<int>(std::count_if(loanHistory.begin(), loanHistory.end(),
            [&student](const LoanRecord& loan) { return loan.studentID == student.studentID; }));
        out << "{"
            << "\"studentID\":" << student.studentID << ","
            << "\"name\":" << JsonHelper::quote(student.name) << ","
            << "\"lastLogin\":" << student.lastLogin << ","
            << "\"activeLoans\":" << active << ","
            << "\"totalBorrows\":" << total
            << "}";
    }
    out << "]}";
    return out.str();
}

std::string LibraryManager::getDsaSnapshotJson(const std::string& rackIdentifier, int traceBookId) const {
    const RackLinkedList* rack = findRackConst(rackIdentifier.empty() ? "MTH-01" : rackIdentifier);
    if (!rack) rack = &MathematicsRack;

    std::vector<int> tracePath;
    bool foundInBst = false;
    if (traceBookId > 0) {
        foundInBst = (bookIndexBST.searchWithTrace(traceBookId, tracePath) != nullptr);
    }

    std::ostringstream out;
    out << "{";
    out << "\"selectedRack\":" << rack->toLinkedListChainJson() << ",";
    out << "\"allRacksSummary\":[";
    auto racks = getAllRackPtrsConst();
    for (size_t i = 0; i < racks.size(); ++i) {
        if (i > 0) out << ",";
        out << "{";
        out << "\"rackCode\":" << JsonHelper::quote(racks[i]->getRackCode()) << ",";
        out << "\"subject\":" << JsonHelper::quote(racks[i]->getSubjectName()) << ",";
        out << "\"listName\":" << JsonHelper::quote(racks[i]->getListVariableName()) << ",";
        out << "\"headAddress\":" << JsonHelper::quote(racks[i]->getHeadAddressHex()) << ",";
        out << "\"nodeCount\":" << racks[i]->countBooks();
        out << "}";
    }
    out << "],";
    out << "\"bst\":" << bookIndexBST.toTreeJson() << ",";
    out << "\"bstTrace\":{";
    out << "\"targetID\":" << traceBookId << ",";
    out << "\"found\":" << (foundInBst ? "true" : "false") << ",";
    out << "\"path\":[";
    for (size_t i = 0; i < tracePath.size(); ++i) {
        if (i > 0) out << ",";
        out << tracePath[i];
    }
    out << "]},";
    out << "\"queue\":" << issueQueue.toJson() << ",";
    out << "\"stack\":" << activityStack.toJson(15);
    out << "}";
    return out.str();
}

std::string LibraryManager::getStatisticsJson() const {
    return getDashboardJson();
}

std::string LibraryManager::getSettingsJson() const {
    auto racks = getAllRackPtrsConst();
    int minShelvesAllowed = 1;
    int minShelfCapAllowed = 1;
    for (const RackLinkedList* r : racks) {
        minShelvesAllowed = std::max(minShelvesAllowed, r->getHighestOccupiedShelfIndex());
        minShelfCapAllowed = std::max(minShelfCapAllowed, r->getMaxBooksOnAnyShelf());
    }

    std::ostringstream out;
    out << "{";
    out << "\"shelvesPerRack\":" << config.shelvesPerRack << ",";
    out << "\"shelfCapacity\":" << config.shelfCapacity << ",";
    out << "\"rackCapacity\":" << config.rackCapacity() << ",";
    out << "\"totalRacks\":" << racks.size() << ",";
    out << "\"totalLibraryCapacity\":" << (config.rackCapacity() * static_cast<int>(racks.size())) << ",";
    out << "\"minShelvesAllowed\":" << minShelvesAllowed << ",";
    out << "\"minShelfCapacityAllowed\":" << minShelfCapAllowed << ",";
    out << "\"totalBooksInMemory\":" << bookIndexBST.size() << ",";
    out << "\"booksDbPath\":" << JsonHelper::quote(booksDbPath) << ",";
    out << "\"configFilePath\":" << JsonHelper::quote(configFilePath);
    out << "}";
    return out.str();
}
