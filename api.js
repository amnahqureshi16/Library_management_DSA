/**
 * Pure REST API client communicating directly with the C++17 HTTP Server.
 * Every operation mutates and reads the actual C++ Linked Lists, BST, Queue, and Stack.
 */
const LibraryAPI = (() => {
  async function request(url, options = {}) {
    const res = await fetch(url, {
      headers: { "Content-Type": "application/json", ...(options.headers || {}) },
      credentials: "same-origin",
      ...options
    });
    const text = await res.text();
    let data = {};
    try {
      data = text ? JSON.parse(text) : {};
    } catch {
      data = { error: text || "Invalid JSON response from C++ server" };
    }
    if (!res.ok) {
      const msg = data.message || data.error || `HTTP ${res.status}`;
      throw new Error(msg);
    }
    return data;
  }

  return {
    health: () => request("/api/health"),
    me: () => request("/api/me"),
    loginStudent: (studentID, name) =>
      request("/api/login/student", { method: "POST", body: JSON.stringify({ studentID, name }) }),
    loginAdmin: (password) =>
      request("/api/login/admin", { method: "POST", body: JSON.stringify({ password }) }),
    logout: () => request("/api/logout", { method: "POST", body: "{}" }),
    getDashboard: () => request("/api/dashboard"),
    getRacks: (includeNodes = true) => request(`/api/racks?includeNodes=${includeNodes ? "1" : "0"}`),
    getRack: (rackId, sortBy = "shelf", sortOrder = "asc") =>
      request(`/api/rack?id=${encodeURIComponent(rackId)}&sortBy=${encodeURIComponent(sortBy)}&sortOrder=${encodeURIComponent(sortOrder)}`),
    getBooks: (subject = "all", sortBy = "id", sortOrder = "asc") =>
      request(`/api/books?subject=${encodeURIComponent(subject)}&sortBy=${encodeURIComponent(sortBy)}&sortOrder=${encodeURIComponent(sortOrder)}`),
    addBook: (payload) =>
      request("/api/books", { method: "POST", body: JSON.stringify(payload) }),
    updateBook: (payload) =>
      request("/api/books", { method: "PUT", body: JSON.stringify(payload) }),
    deleteBook: (bookID) =>
      request(`/api/books?id=${encodeURIComponent(bookID)}`, { method: "DELETE" }),
    searchBooks: (q, mode = "all", subject = "all", sortBy = "title", sortOrder = "asc") =>
      request(`/api/search?q=${encodeURIComponent(q)}&mode=${encodeURIComponent(mode)}&subject=${encodeURIComponent(subject)}&sortBy=${encodeURIComponent(sortBy)}&sortOrder=${encodeURIComponent(sortOrder)}`),
    getCirculation: () => request("/api/circulation"),
    issueBook: (bookID, borrowerName, studentID = 0) =>
      request("/api/issue", { method: "POST", body: JSON.stringify({ bookID, borrowerName, studentID }) }),
    returnBook: (bookID) =>
      request("/api/return", { method: "POST", body: JSON.stringify({ bookID }) }),
    issueSelf: (bookID) =>
      request("/api/student/issue", { method: "POST", body: JSON.stringify({ bookID }) }),
    returnSelf: (bookID) =>
      request("/api/student/return", { method: "POST", body: JSON.stringify({ bookID }) }),
    enqueueRequest: (bookID) =>
      request("/api/queue/enqueue", { method: "POST", body: JSON.stringify({ bookID }) }),
    resolveRequest: (requestID, action) =>
      request("/api/queue/resolve", { method: "POST", body: JSON.stringify({ requestID, action }) }),
    processNextRequest: () =>
      request("/api/queue/process", { method: "POST", body: "{}" }),
    getStudentDashboard: () => request("/api/student/dashboard"),
    getStudentLoans: () => request("/api/student/loans"),
    getStudentHistory: () => request("/api/student/history"),
    getStudentRequests: () => request("/api/student/requests"),
    getStudents: () => request("/api/students"),
    addRack: (payload) =>
      request("/api/racks", { method: "POST", body: JSON.stringify(payload) }),
    deleteRack: (rackCode) =>
      request(`/api/racks?code=${encodeURIComponent(rackCode)}`, { method: "DELETE" }),
    undoLast: () =>
      request("/api/stack/undo", { method: "POST", body: "{}" }),
    getDsaSnapshot: (rack = "MTH-01", traceId = 0) =>
      request(`/api/dsa?rack=${encodeURIComponent(rack)}&traceId=${encodeURIComponent(traceId)}`),
    getStatistics: () => request("/api/statistics"),
    getSettings: () => request("/api/settings"),
    saveSettings: (shelvesPerRack, shelfCapacity) =>
      request("/api/settings", { method: "POST", body: JSON.stringify({ shelvesPerRack, shelfCapacity }) }),
    resetSampleData: () =>
      request("/api/reset-sample", { method: "POST", body: "{}" })
  };
})();
