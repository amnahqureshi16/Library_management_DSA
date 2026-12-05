#include "../include/IssueQueue.hpp"
#include "../include/JsonHelper.hpp"
#include <sstream>

IssueRequestQueue::IssueRequestQueue()
    : front(nullptr), rear(nullptr), count(0), nextRequestCounter(1) {}

IssueRequestQueue::~IssueRequestQueue() {
    clear();
}

void IssueRequestQueue::clear() {
    IssueRequestNode* curr = front;
    while (curr != nullptr) {
        IssueRequestNode* toDelete = curr;
        curr = curr->next;
        delete toDelete;
    }
    front = nullptr;
    rear = nullptr;
    count = 0;
}

int IssueRequestQueue::enqueue(int bookID,
                               const std::string& bookTitle,
                               const std::string& subject,
                               const std::string& studentName,
                               const std::string& studentID,
                               const std::string& timestamp) {
    int reqId = nextRequestCounter++;
    IssueRequestNode* newNode = new IssueRequestNode(
        reqId, bookID, bookTitle, subject, studentName, studentID, timestamp
    );

    if (rear == nullptr) {
        front = rear = newNode;
    } else {
        rear->next = newNode;
        rear = newNode;
    }
    ++count;
    return reqId;
}

bool IssueRequestQueue::dequeue(IssueRequestNode& outRequest) {
    if (front == nullptr) return false;

    IssueRequestNode* toDelete = front;
    outRequest = *toDelete;
    outRequest.next = nullptr;

    front = front->next;
    if (front == nullptr) {
        rear = nullptr;
    }
    delete toDelete;
    --count;
    return true;
}

bool IssueRequestQueue::dequeueForBook(int bookID, IssueRequestNode& outRequest) {
    IssueRequestNode* previous = nullptr;
    IssueRequestNode* current = front;
    while (current != nullptr && current->bookID != bookID) {
        previous = current;
        current = current->next;
    }
    if (current == nullptr) return false;

    outRequest = *current;
    outRequest.next = nullptr;
    if (previous == nullptr) {
        front = current->next;
    } else {
        previous->next = current->next;
    }
    if (rear == current) rear = previous;
    delete current;
    --count;
    return true;
}

bool IssueRequestQueue::dequeueByRequestID(int requestID, IssueRequestNode& outRequest) {
    IssueRequestNode* previous = nullptr;
    IssueRequestNode* current = front;
    while (current != nullptr && current->requestID != requestID) {
        previous = current;
        current = current->next;
    }
    if (current == nullptr) return false;

    outRequest = *current;
    outRequest.next = nullptr;
    if (previous == nullptr) {
        front = current->next;
    } else {
        previous->next = current->next;
    }
    if (rear == current) rear = previous;
    delete current;
    --count;
    return true;
}

void IssueRequestQueue::restore(const std::vector<IssueRequestNode>& requests) {
    clear();
    for (const IssueRequestNode& request : requests) {
        IssueRequestNode* newNode = new IssueRequestNode(
            request.requestID, request.bookID, request.bookTitle, request.subject,
            request.studentName, request.studentID, request.requestedAt
        );
        if (rear == nullptr) {
            front = rear = newNode;
        } else {
            rear->next = newNode;
            rear = newNode;
        }
        ++count;
        if (request.requestID >= nextRequestCounter) {
            nextRequestCounter = request.requestID + 1;
        }
    }
}

std::vector<IssueRequestNode> IssueRequestQueue::toVector() const {
    std::vector<IssueRequestNode> items;
    IssueRequestNode* curr = front;
    while (curr != nullptr) {
        items.push_back(*curr);
        curr = curr->next;
    }
    return items;
}

std::string IssueRequestQueue::toJson() const {
    std::ostringstream out;
    out << "{";
    out << "\"size\":" << count << ",";
    out << "\"items\":[";
    IssueRequestNode* curr = front;
    int idx = 0;
    while (curr != nullptr) {
        if (idx > 0) out << ",";
        out << "{";
        out << "\"position\":" << (idx + 1) << ",";
        out << "\"requestID\":" << curr->requestID << ",";
        out << "\"bookID\":" << curr->bookID << ",";
        out << "\"bookTitle\":" << JsonHelper::quote(curr->bookTitle) << ",";
        out << "\"subject\":" << JsonHelper::quote(curr->subject) << ",";
        out << "\"studentName\":" << JsonHelper::quote(curr->studentName) << ",";
        out << "\"studentID\":" << JsonHelper::quote(curr->studentID) << ",";
        out << "\"requestedAt\":" << JsonHelper::quote(curr->requestedAt);
        out << "}";
        curr = curr->next;
        ++idx;
    }
    out << "]}";
    return out.str();
}
