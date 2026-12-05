# Smart Library

A library management system with separate Student and Admin portals, a searchable book catalog, borrowing requests, and a visual shelf map. Its warm mocha, cream, terracotta and sage interface is backed by a C++17 catalog and circulation system.

---

## 1. System Architecture & Folder Structure

```text
SystemLibraryManagementSystem_DSA/
├── README.md                          # Documentation, compile/run steps & DSA viva guide
├── Makefile                           # Cross-platform build script (g++)
├── build.bat                          # Windows compiler auto-detector (g++ / clang++ / MSVC)
├── run.bat                            # Builds if needed, opens browser & starts C++ server
│
├── backend/
│   ├── include/
│   │   ├── BookNode.hpp               # BookNode struct, BookRecord & LibraryConfig
│   │   ├── RackLinkedList.hpp         # Singly Linked List class for a Subject Rack
│   │   ├── BookBST.hpp                # Binary Search Tree (keyed by bookID)
│   │   ├── IssueQueue.hpp             # FIFO Linked Queue for issue requests
│   │   ├── OperationStack.hpp         # LIFO Linked Stack for activity feed & Undo
│   │   ├── LibrarySorter.hpp          # C++ Merge Sort (Title & Book ID)
│   │   ├── LibraryManager.hpp         # Subject racks, student accounts, loans & persistence
│   │   ├── JsonHelper.hpp             # Dependency-free JSON serializer/parser
│   │   └── HttpServer.hpp             # Native C++17 HTTP/1.1 Server (Winsock2 / POSIX)
│   └── src/
│       ├── RackLinkedList.cpp
│       ├── BookBST.cpp
│       ├── IssueQueue.cpp
│       ├── OperationStack.cpp
│       ├── LibrarySorter.cpp
│       ├── LibraryManager.cpp
│       ├── HttpServer.cpp
│       └── main.cpp
│
├── data/
│   ├── sample_books.db                # Pre-populated catalog across all 12 subjects
│   ├── library_books.db               # Active persisted library state
│   ├── library_config.cfg             # Configurable shelvesPerRack & shelfCapacity
│   ├── students.db                    # Student profiles and last sign-in times
│   ├── loan_history.db                # Student issue, return and fine records
│   ├── issue_requests.db              # Pending FIFO requests
│   └── custom_racks.db                # Admin-created subject racks
│
└── frontend/
    ├── index.html                     # Student and Admin portal UI shell
    ├── css/styles.css                 # Ivory/Navy/Sage/Yellow theme & 3D bookshelves
    └── js/
        ├── api.js                     # REST client calling C++ backend endpoints
        ├── visualShelf.js             # Physical rack, shelf, spine/cover & slot renderer
        ├── dsaVisualizer.js           # Linked List, BST SVG, Queue, Stack & Sort views
        ├── charts.js                  # SVG analytics charts & shelf heatmap
        └── app.js                     # Page controllers, modals & live synchronization
```

---

## 2. Subject Collection Overview

The catalog is organized into 12 university-level subject collections:

- **MTH-01** — Mathematics & Applied Sciences
- **LIT-01** — English Language & Literature
- **PHY-01** — Physics & Astronomy
- **CHM-01** — Chemistry & Chemical Sciences
- **CSE-01** — Computer Science & Information Technology
- **BUS-01** — Business Administration & Management
- **FIN-01** — Accounting, Finance & Auditing
- **ECO-01** — Economics & Public Policy
- **PSY-01** — Psychology & Behavioral Sciences
- **SOC-01** — Sociology & Social Research
- **URD-01** — Urdu Fiction
- **ENG-01** — English Fiction

The sample catalog contains at least 10 books in every collection. On upgrade, the server adds missing sample books to collections below that minimum while preserving existing book records.

---

## 3. Data Structures & Algorithms Implemented in C++

| Data Structure / Algorithm | C++ Class | Purpose in Library | Time Complexity |
| :--- | :--- | :--- | :--- |
| **Singly Linked List (×12)** | `RackLinkedList` | Independent dynamic storage per subject rack (`head -> BookNode -> ... -> NULL`) | Insert tail: `O(n)`, Delete: `O(n)`, Traverse: `O(n)` |
| **Binary Search Tree** | `BookBST` | Global fast lookup by `bookID`, uniqueness validation, and search-path tracing | Search / Insert / Delete: `O(log n)` average |
| **FIFO Queue (Linked)** | `IssueRequestQueue` | Maintains pending student requests in FIFO order; staff can resolve individual requests | Enqueue/front dequeue: `O(1)`, targeted resolution: `O(n)` |
| **LIFO Stack (Linked)** | `OperationStack` | Tracks recent library activities and powers real **Undo** (`Pop` & revert) | Push: `O(1)`, Pop: `O(1)` |
| **Merge Sort** | `LibrarySorter` | Sorts book collections alphabetically by Title or numerically by Book ID | Guaranteed `O(n log n)` |

---

## 4. How to Compile and Run Locally

### Option A: Windows (One-Click)
1. Ensure a C++17 compiler is installed (e.g., MinGW-w64 `g++`, `clang++`, or MSVC `cl`).
   - Quick install via PowerShell if needed:
     ```powershell
     winget install BrechtSanders.WinLibs.POSIX.UCRT
     ```
2. Double-click **`run.bat`** (or run `.\build.bat` then `.\library_server.exe 8080 data frontend` in terminal).
3. Open **http://localhost:8080** in your browser.

### Option B: Manual `g++` Command (Windows)
```powershell
g++ -std=c++17 -O2 -Wall -Wextra -Ibackend/include ^
  backend/src/main.cpp backend/src/RackLinkedList.cpp backend/src/BookBST.cpp ^
  backend/src/IssueQueue.cpp backend/src/OperationStack.cpp backend/src/LibrarySorter.cpp ^
  backend/src/LibraryManager.cpp backend/src/HttpServer.cpp ^
  -o library_server.exe -lws2_32

.\library_server.exe 8080 data frontend
```

### Option C: Linux / macOS
```bash
make
./library_server 8080 data frontend
```
Then visit **http://localhost:8080**.

### Option D: Docker (Recommended on Windows 11 with Smart App Control Enabled)
If Windows 11 **Smart App Control** blocks locally compiled unsigned `.exe` binaries on your machine, run the exact same C++17 backend inside Docker:
```powershell
.\run-docker.bat
```
Or manually:
```powershell
docker compose up -d --build
```
Then open **http://localhost:8080**.

## 5. Portal Sign-In and Data

- **Student portal:** sign in with a student ID and name. The first sign-in creates a local student profile; later sign-ins must use the same name for that ID.
- **Admin portal:** the local development password is `admin123`. To change it in PowerShell before starting Docker:
  ```powershell
  $env:SMART_LIBRARY_ADMIN_PASSWORD = "choose-a-local-password"
  docker compose up -d --build
  ```
  Keep the password in your environment; do not commit it to source files.
- **Demo student accounts** are seeded on the first server start:

  | Student ID | Name |
  | --- | --- |
  | 2401001 | Amina Rahman |
  | 2401002 | Bilal Ahmed |
  | 2401003 | Sara Khalid |
  | 2401004 | Hamza Tariq |

  The demo dataset includes additional titles across the 12 subject racks, active and returned loans (including a fine example), and queued issue requests. Seeding runs once and is recorded in `data/demo_data_seeded.flag`, so later restarts preserve changes made by students and admins. The catalog additions are also included in `data/sample_books.db` for a sample-data reset.
- Student loans are limited to three active books. Loans are due after seven days; overdue fines accrue at Rs. 10 per day.
- Admins review each pending borrowing request individually. Accepting an available-book request creates a student loan visible in **My Books**; rejecting removes only that request. Requests stay pending when the book is unavailable or the student has reached the loan limit, and returning a book does not issue it automatically.
- Catalog, student, loan, request-queue, rack and shelf-geometry data are stored as files in `data/` and persist when the Docker container restarts.
- Visual shelf styling uses a warm **mocha, cream and terracotta** interface palette. Books available on shelves use muted **sage green**, issued books use **red**, and empty shelf spaces use **yellow**.
