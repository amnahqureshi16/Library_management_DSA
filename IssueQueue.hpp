#ifndef ISSUE_QUEUE_HPP
#define ISSUE_QUEUE_HPP

#include <string>
#include <vector>

/**
 * Node in the FIFO Linked Queue for pending book issue requests.
 */
struct IssueRequestNode {
    int requestID;
    int bookID;
    std::string bookTitle;
    std::string subject;
    std::string studentName;
    std::string studentID;
    std::string requestedAt;
    IssueRequestNode* next;

    IssueRequestNode(int reqId,
                     int bId,
                     const std::string& title,
                     const std::string& subj,
                     const std::string& sName,
                     const std::string& sId,
                     const std::string& timestamp)
        : requestID(reqId),
          bookID(bId),
          bookTitle(title),
          subject(subj),
          studentName(sName),
          studentID(sId),
          requestedAt(timestamp),
          next(nullptr) {}
};

/**
 * Linked-List FIFO Queue managing book issue requests.
 */
class IssueRequestQueue {
private:
    IssueRequestNode* front;
    IssueRequestNode* rear;
    int count;
    int nextRequestCounter;

public:
    IssueRequestQueue();
    ~IssueRequestQueue();

    IssueRequestQueue(const IssueRequestQueue&) = delete;
    IssueRequestQueue& operator=(const IssueRequestQueue&) = delete;

    int enqueue(int bookID,
                const std::string& bookTitle,
                const std::string& subject,
                const std::string& studentName,
                const std::string& studentID,
                const std::string& timestamp);

    bool dequeue(IssueRequestNode& outRequest);
    bool dequeueForBook(int bookID, IssueRequestNode& outRequest);
    bool dequeueByRequestID(int requestID, IssueRequestNode& outRequest);
    const IssueRequestNode* peek() const { return front; }
    bool isEmpty() const { return front == nullptr; }
    int size() const { return count; }
    void clear();
    void restore(const std::vector<IssueRequestNode>& requests);

    std::vector<IssueRequestNode> toVector() const;
    std::string toJson() const;
};

#endif // ISSUE_QUEUE_HPP
