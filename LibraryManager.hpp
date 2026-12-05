#ifndef LIBRARY_MANAGER_HPP
#define LIBRARY_MANAGER_HPP

#include "BookBST.hpp"
#include "BookNode.hpp"
#include "IssueQueue.hpp"
#include "LibrarySorter.hpp"
#include "OperationStack.hpp"
#include "RackLinkedList.hpp"
#include <memory>
#include <string>
#include <vector>

struct StudentRecord {
    int studentID = 0;
    std::string name;
    long long lastLogin = 0;
};

struct LoanRecord {
    int transactionID = 0;
    int studentID = 0;
    std::string studentName;
    int bookID = 0;
    long long issueDate = 0;
    long long dueDate = 0;
    long long returnDate = 0;
    int fine = 0;
    bool returned = false;
};

/**
 * Central C++ coordinator managing all 12 independent subject racks,
 * the BookBST index, the FIFO IssueRequestQueue, the LIFO OperationStack,
 * Merge Sort queries, and file persistence.
 */
class LibraryManager {
private:
    LibraryConfig config;

    // One subject rack per collection
    RackLinkedList MathematicsRack;
    RackLinkedList EnglishRack;
    RackLinkedList PhysicsRack;
    RackLinkedList ChemistryRack;
    RackLinkedList ComputerScienceRack;
    RackLinkedList BBARack;
    RackLinkedList AccountingRack;
    RackLinkedList EconomicsRack;
    RackLinkedList PsychologyRack;
    RackLinkedList SociologyRack;
    RackLinkedList UrduFictionRack;
    RackLinkedList EnglishFictionRack;
    std::vector<std::unique_ptr<RackLinkedList>> customRacks;

    // Additional C++ Data Structures
    BookBST bookIndexBST;
    IssueRequestQueue issueQueue;
    OperationStack activityStack;
    std::vector<StudentRecord> students;
    std::vector<LoanRecord> loanHistory;
    int nextTransactionID;

    // Persistence file paths
    std::string dataDir;
    std::string booksDbPath;
    std::string sampleDbPath;
    std::string configFilePath;
    std::string studentsDbPath;
    std::string loansDbPath;
    std::string requestsDbPath;
    std::string customRacksDbPath;
    std::string demoSeedMarkerPath;

    // Helper lookup returning a pointer to one of the member racks
    std::vector<RackLinkedList*> getAllRackPtrs();
    std::vector<const RackLinkedList*> getAllRackPtrsConst() const;
    RackLinkedList* findRack(const std::string& rackIdentifier);
    const RackLinkedList* findRackConst(const std::string& rackIdentifier) const;

    static std::string currentTimestamp();
    static std::string toLower(const std::string& s);
    static std::string escapeField(const std::string& s);
    static std::string unescapeField(const std::string& s);
    static std::string pickDefaultSpineColor(int bookID, const std::string& subject);

    bool loadConfig();
    bool saveConfig() const;
    bool loadCustomRacks();
    bool saveCustomRacks() const;
    bool loadStudents();
    bool saveStudents() const;
    bool loadLoanHistory();
    bool saveLoanHistory() const;
    bool loadIssueRequests();
    bool saveIssueRequests() const;
    bool seedDemoData(std::string& error);
    bool loadBooksFromFile(const std::string& path,
                           bool clearExisting = true,
                           bool fillRacksToMinimum = false);
    bool saveBooksToFile() const;
    void seedBuiltInSampleData();
    void rebuildBST();
    int activeLoanCount(int studentID) const;
    StudentRecord* findStudent(int studentID);
    const StudentRecord* findStudent(int studentID) const;
    bool finishLoan(int bookID, long long returnDate, int studentID = 0);

public:
    explicit LibraryManager(const std::string& dataDirectory = "data");

    void initialize();

    bool authenticateStudent(int studentID,
                            const std::string& name,
                            StudentRecord& student,
                            std::string& message);

    bool addRack(const std::string& rackCode,
                 const std::string& subject,
                 int shelves,
                 int shelfCapacity,
                 std::string& message);
    bool deleteRack(const std::string& rackCode, std::string& message);

    // --- Book CRUD (updates actual Rack Linked List + BST + Stack + File) ---
    bool addBook(int bookID,
                 const std::string& title,
                 const std::string& author,
                 const std::string& subjectOrRack,
                 const std::string& shelfNumber,
                 const std::string& spineColor,
                 std::string& message,
                 bool recordUndo = true);

    bool deleteBook(int bookID, std::string& message, bool recordUndo = true);

    bool updateBook(int bookID,
                    const std::string& title,
                    const std::string& author,
                    const std::string& newSubjectOrRack,
                    const std::string& newShelfNumber,
                    const std::string& newSpineColor,
                    std::string& message);

    // --- Issue & Return + FIFO Queue ---
    bool issueBook(int bookID,
                   const std::string& borrowerName,
                   std::string& message,
                   bool recordUndo = true,
                   int studentID = 0);

    bool returnBook(int bookID,
                    std::string& message,
                    bool recordUndo = true,
                    int studentID = 0);

    int enqueueIssueRequest(int bookID,
                            const std::string& studentName,
                            const std::string& studentID,
                            std::string& message);

    bool resolveIssueRequest(int requestID, bool accept, std::string& message);
    bool processNextIssueRequest(std::string& message);

    // --- Undo Stack ---
    bool undoLastOperation(std::string& message);

    // --- Search & Sorting ---
    std::vector<BookRecord> searchBooks(const std::string& query,
                                        const std::string& mode,
                                        const std::string& subjectFilter,
                                        const std::string& sortBy,
                                        const std::string& sortOrder) const;

    std::vector<BookRecord> getAllBooksSorted(const std::string& subjectFilter,
                                              const std::string& sortBy,
                                              const std::string& sortOrder) const;

    // --- Settings & Reset ---
    bool updateSettings(int shelvesPerRack, int shelfCapacity, std::string& message);
    bool resetToSampleData(std::string& message);

    // --- JSON Endpoints Serializers ---
    std::string getDashboardJson() const;
    std::string getAllRacksJson(bool includeNodes = true) const;
    std::string getSingleRackJson(const std::string& rackIdentifier,
                                  const std::string& sortBy = "shelf",
                                  const std::string& sortOrder = "asc") const;
    std::string getBooksJson(const std::string& subjectFilter,
                             const std::string& sortBy,
                             const std::string& sortOrder) const;
    std::string getSearchJson(const std::string& query,
                              const std::string& mode,
                              const std::string& subjectFilter,
                              const std::string& sortBy,
                              const std::string& sortOrder) const;
    std::string getCirculationJson() const;
    std::string getStudentDashboardJson(int studentID) const;
    std::string getStudentLoansJson(int studentID, bool includeReturned) const;
    std::string getStudentRequestsJson(int studentID) const;
    std::string getStudentsJson() const;
    std::string getDsaSnapshotJson(const std::string& rackIdentifier, int traceBookId) const;
    std::string getStatisticsJson() const;
    std::string getSettingsJson() const;
};

#endif // LIBRARY_MANAGER_HPP
