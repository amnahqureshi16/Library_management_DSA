/**
 * Smart Library frontend controller.
 */
(() => {
  const esc = (s) => VisualShelf.escHtml(s);

  const state = {
    portal: "student",
    user: null,
    currentPage: "dashboard",
    racks: [],
    config: { shelvesPerRack: 5, shelfCapacity: 10 },
    displayMode: "spine",
    visualFilter: "all",
    highlightBookId: null,
    highlightQuery: "",
    selectedRackDetail: "MTH-01",
    requestBookId: "",
    booksCache: []
  };

  const PAGE_META = {
    "dashboard": ["Library overview", "A clear view of your library"],
    "student-dashboard": ["My dashboard", "Your loans and library activity"],
    "visual-library": ["Browse shelves", "Find books by subject and shelf location"],
    "subject-racks": ["Subject racks", "Books and capacity by subject"],
    "rack-details": ["Rack details", "Shelf locations and books in this rack"],
    "book-management": ["Book catalog", "Add, update, and organize library books"],
    "search-books": ["Find a book", "Search the catalog and locate books on the shelves"],
    "student-requests": ["Borrowing requests", "Request a book from library staff"],
    "my-books": ["My books", "Your current loans and pending requests"],
    "borrow-history": ["Borrowing history", "Your previous loans and returns"],
    "profile": ["My profile", "Your account details and library summary"],
    "students": ["Students", "Registered student accounts and borrowing activity"],
    "issue-return": ["Issue & return", "Manage circulation and borrowing requests"],
    "statistics": ["Library reports", "Capacity and availability across the library"],
    "settings": ["Library settings", "Manage shelf capacity and sample data"]
  };

  function showToast(message, type = "info") {
    const container = document.getElementById("toastContainer");
    const el = document.createElement("div");
    el.className = `toast ${type}`;
    el.textContent = message;
    container.appendChild(el);
    setTimeout(() => el.remove(), 4200);
  }

  async function checkBackendHealth() {
    const pill = document.getElementById("backendStatusPill");
    try {
      await LibraryAPI.health();
      pill.className = "backend-pill online";
      pill.innerHTML = `<span class="status-dot"></span><span>Server: Connected</span>`;
    } catch {
      pill.className = "backend-pill offline";
      pill.innerHTML = `<span class="status-dot"></span><span>Server: Offline</span>`;
    }
  }

  function populateRackAndShelfSelectors(shelvesPerRack = state.config.shelvesPerRack) {
    const racks = state.racks;
    const subjectOpts = racks.map(
      (r) => `<option value="${esc(r.subject)}">${esc(r.rackCode)} – ${esc(r.subject)}</option>`
    ).join("");
    const allPlusSubjects = `<option value="all">All ${racks.length} Subject Collections</option>` + subjectOpts;

    ["bmSubject", "mAddSubject"].forEach((id) => {
      const el = document.getElementById(id);
      if (el) {
        const prev = el.value;
        el.innerHTML = subjectOpts;
        if (prev && [...el.options].some((o) => o.value === prev)) el.value = prev;
      }
    });

    ["visualRackFilter", "bmFilterSubject", "searchSubjectSelect"].forEach((id) => {
      const el = document.getElementById(id);
      if (el) {
        const prev = el.value;
        el.innerHTML = allPlusSubjects;
        if (prev && [...el.options].some((o) => o.value === prev)) el.value = prev;
      }
    });

    const rackCodeOpts = racks.map(
      (r) => `<option value="${esc(r.rackCode)}">${esc(r.rackCode)} – ${esc(r.subject)}</option>`
    ).join("");
    ["rackDetailSelect"].forEach((id) => {
      const el = document.getElementById(id);
      if (el) {
        const previous = el.value || state.selectedRackDetail;
        el.innerHTML = rackCodeOpts;
        el.value = racks.some((rack) => rack.rackCode === previous)
          ? previous
          : (racks[0] ? racks[0].rackCode : "");
        state.selectedRackDetail = el.value;
      }
    });
    updateShelfOptions("bmSubject", "bmShelf", shelvesPerRack);
    updateShelfOptions("mAddSubject", "mAddShelf", shelvesPerRack);
  }

  function updateShelfOptions(subjectSelectId, shelfSelectId, fallbackCount = state.config.shelvesPerRack) {
    const subjectSelect = document.getElementById(subjectSelectId);
    const shelfSelect = document.getElementById(shelfSelectId);
    if (!subjectSelect || !shelfSelect) return;
    const rack = state.racks.find((item) => item.subject === subjectSelect.value);
    const count = rack ? rack.totalShelves : fallbackCount;
    const previous = shelfSelect.value;
    shelfSelect.innerHTML = Array.from({ length: count }, (_, index) => {
      const label = `Shelf ${String(index + 1).padStart(2, "0")}`;
      return `<option value="${label}">${label}</option>`;
    }).join("");
    if ([...shelfSelect.options].some((option) => option.value === previous)) {
      shelfSelect.value = previous;
    }
  }

  async function refreshMetadata() {
    const racksRes = await LibraryAPI.getRacks(false);
    state.racks = racksRes.racks || [];
    if (state.portal === "admin") {
      const settingsRes = await LibraryAPI.getSettings();
      state.config = {
        shelvesPerRack: settingsRes.shelvesPerRack,
        shelfCapacity: settingsRes.shelfCapacity
      };
    } else if (state.racks.length) {
      state.config = {
        shelvesPerRack: state.racks[0].totalShelves,
        shelfCapacity: state.racks[0].shelfCapacity
      };
    }
    populateRackAndShelfSelectors(state.config.shelvesPerRack);
    updateCapacityHint("bmSubject", "bmShelf", "bmCapacityHint");
    updateCapacityHint("mAddSubject", "mAddShelf", "mAddCapacityHint");
  }

  function updateCapacityHint(subjectSelectId, shelfSelectId, hintId) {
    const subjEl = document.getElementById(subjectSelectId);
    const shelfEl = document.getElementById(shelfSelectId);
    const hintEl = document.getElementById(hintId);
    if (!subjEl || !shelfEl || !hintEl) return;

    const rack = state.racks.find((r) => r.subject === subjEl.value);
    if (!rack) {
      hintEl.textContent = "";
      return;
    }
    const shelf = (rack.shelves || []).find((s) => s.shelfNumber === shelfEl.value);
    const sOcc = shelf ? shelf.occupied : 0;
    const sCap = shelf ? shelf.capacity : rack.shelfCapacity;
    const fullBadge = sOcc >= sCap ? ` — <strong style="color:var(--danger);">SHELF FULL!</strong>` : "";
    hintEl.innerHTML = `<strong>${esc(rack.rackCode)} (${esc(rack.listName)}):</strong> ${rack.occupiedSpaces}/${rack.totalCapacity} occupied (${rack.availableSpaces} free) • <strong>${esc(shelfEl.value)}:</strong> ${sOcc}/${sCap} books${fullBadge}`;
  }

  // ---------------- Navigation ----------------
  async function navigateTo(pageId, extra = {}) {
    const navItem = [...document.querySelectorAll(".nav-item")].find((item) => item.dataset.page === pageId);
    const allowedPortals = navItem ? navItem.dataset.portals.split(/\s+/) : [];
    if (!navItem || !allowedPortals.includes(state.portal)) {
      pageId = state.portal === "student" ? "student-dashboard" : "dashboard";
    }

    state.currentPage = pageId;
    document.querySelectorAll(".nav-item").forEach((btn) => {
      btn.classList.toggle("active", btn.dataset.page === pageId);
    });
    document.querySelectorAll(".page-view").forEach((sec) => {
      sec.classList.toggle("active", sec.id === `page-${pageId}`);
    });
    const meta = PAGE_META[pageId] || ["Library", ""];
    document.getElementById("pageTitle").textContent = meta[0];
    document.getElementById("pageSubtitle").textContent = meta[1];
    document.getElementById("sidebar").classList.remove("open");

    await renderCurrentPage(extra);
  }

  async function activateSession(user) {
    state.user = user;
    state.portal = user.role;
    document.body.dataset.portal = user.role;
    document.getElementById("loginScreen").hidden = true;
    document.getElementById("appShell").hidden = false;
    const displayName = user.role === "admin" ? "Administrator" : user.studentName;
    document.getElementById("sidebarUserName").textContent = displayName;
    document.getElementById("topbarUserName").textContent = displayName;
    document.getElementById("topbarUserRole").textContent = user.role === "admin" ? "Admin portal" : `Student · ${user.studentID}`;
    document.getElementById("sidebarAvatar").textContent = displayName.charAt(0).toUpperCase();
    document.getElementById("topbarAvatar").textContent = displayName.charAt(0).toUpperCase();
    document.querySelectorAll("[data-portals]").forEach((el) => {
      el.hidden = !el.dataset.portals.split(/\s+/).includes(user.role);
    });
    const firstPage = user.role === "student" ? "student-dashboard" : "dashboard";
    await navigateTo(firstPage);
  }

  function showLogin() {
    state.user = null;
    document.getElementById("appShell").hidden = true;
    document.getElementById("loginScreen").hidden = false;
  }

  async function renderCurrentPage(extra = {}) {
    try {
      await refreshMetadata();
      switch (state.currentPage) {
        case "dashboard": await renderDashboard(); break;
        case "student-dashboard": await renderStudentDashboard(); break;
        case "visual-library": await renderVisualLibrary(extra); break;
        case "subject-racks": await renderSubjectRacks(); break;
        case "rack-details": await renderRackDetails(); break;
        case "book-management": await renderBookManagement(); break;
        case "search-books": await renderSearchPage(extra); break;
        case "student-requests": await renderStudentRequests(); break;
        case "my-books": await renderStudentLoans(); break;
        case "borrow-history": await renderStudentHistory(); break;
        case "profile": await renderProfile(); break;
        case "students": await renderStudents(); break;
        case "issue-return": await renderCirculation(); break;
        case "statistics": await renderStatistics(); break;
        case "settings": await renderSettings(); break;
      }
    } catch (err) {
      showToast(err.message || "Unable to load library data", "error");
    }
  }

  // ---------------- 1. DASHBOARD ----------------
  async function renderDashboard() {
    const data = await LibraryAPI.getDashboard();

    document.getElementById("dashboardKpis").innerHTML = `
      <div class="kpi-card accent-navy">
        <span class="kpi-label">Total Racks</span>
        <span class="kpi-value">${data.totalRacks}</span>
        <span class="kpi-sub">Across all library subjects</span>
      </div>
      <div class="kpi-card accent-navy">
        <span class="kpi-label">Total Shelves</span>
        <span class="kpi-value">${data.totalShelves}</span>
        <span class="kpi-sub">${data.shelvesPerRack} shelves × ${data.shelfCapacity} slots</span>
      </div>
      <div class="kpi-card accent-green">
        <span class="kpi-label">Total Books</span>
        <span class="kpi-value">${data.totalBooks}</span>
        <span class="kpi-sub">In the library catalog</span>
      </div>
      <div class="kpi-card accent-green">
        <span class="kpi-label">Available Books</span>
        <span class="kpi-value">${data.availableBooks}</span>
        <span class="kpi-sub">Ready for borrowing</span>
      </div>
      <div class="kpi-card accent-navy">
        <span class="kpi-label">Issued Books</span>
        <span class="kpi-value">${data.issuedBooks}</span>
        <span class="kpi-sub">Pending Queue: ${data.pendingRequests}</span>
      </div>
      <div class="kpi-card accent-navy">
        <span class="kpi-label">Overall Capacity</span>
        <span class="kpi-value">${data.totalCapacity}</span>
        <span class="kpi-sub">Total physical slots</span>
      </div>
      <div class="kpi-card accent-green">
        <span class="kpi-label">Occupied Space</span>
        <span class="kpi-value">${data.occupiedSpaces}</span>
        <span class="kpi-sub">${data.occupancyPercent}% occupied</span>
      </div>
      <div class="kpi-card accent-yellow">
        <span class="kpi-label">Remaining Space</span>
        <span class="kpi-value">${data.remainingSpaces}</span>
        <span class="kpi-sub">Available empty shelf slots</span>
      </div>
    `;

    const sampleData = data.sampleData || {};
    const sampleDataCard = document.getElementById("sampleDataCard");
    const sampleDataMetrics = [
      ["books", "Catalog titles"],
      ["students", "Student accounts"],
      ["loans", "Loan records"],
      ["requests", "Pending requests"]
    ];
    const hasSampleData = sampleDataMetrics.some(([key]) => Number(sampleData[key]) > 0);
    sampleDataCard.hidden = !hasSampleData;
    if (hasSampleData) {
      document.getElementById("sampleDataMetrics").innerHTML = sampleDataMetrics.map(([key, label]) => `
        <div class="sample-data-metric">
          <strong>${Number(sampleData[key]) || 0}</strong>
          <span>${label}</span>
        </div>
      `).join("");
    }

    document.getElementById("dashboardCapacityHero").innerHTML = `
      <div class="capacity-hero-stats">
        <div>
          <h2 style="margin:0; color:var(--navy-deep);">Overall Library Storage Utilization</h2>
          <p class="muted">Green is occupied, red is issued, and yellow is empty shelf space.</p>
        </div>
        <div style="display:flex; gap:8px; flex-wrap:wrap; align-items:center;">
          <span class="cap-pill green">On shelf: ${data.availableBooks}</span>
          <span class="cap-pill badge-red">Issued: ${data.issuedBooks}</span>
          <span class="cap-pill yellow">Free spaces: ${data.remainingSpaces}</span>
          <span class="cap-pill navy">Capacity: ${data.totalCapacity}</span>
        </div>
      </div>
      ${VisualShelf.renderCapacityBar(data.occupiedSpaces, data.totalCapacity)}
    `;

    document.getElementById("dashboardRackBars").innerHTML = (data.racks || []).map((r) => `
      <div class="rack-mini-row" data-open-rack="${esc(r.rackCode)}">
        <div class="rack-mini-top">
          <span><strong>${esc(r.rackCode)}</strong> – ${esc(r.subject)}</span>
          <span>${r.occupiedSpaces}/${r.totalCapacity} (${r.occupancyPercent}%)</span>
        </div>
        ${VisualShelf.renderCapacityBar(r.occupiedSpaces, r.totalCapacity, true)}
      </div>
    `).join("");

    const activities = (data.recentActivities && data.recentActivities.items) || [];
    document.getElementById("dashboardActivityList").innerHTML = activities.length
      ? activities.map((act) => `
        <div class="activity-item">
          <div class="activity-top">
            <span class="badge ${act.isTop ? "badge-green" : "badge-navy"}">${esc(act.type)}</span>
            <span class="muted" style="font-size:0.74rem;">${esc(act.timestamp)}</span>
          </div>
          <div style="font-size:0.84rem;">${esc(act.description)}</div>
        </div>
      `).join("")
      : `<p class="muted">No recent operations recorded yet.</p>`;
  }

  function formatDate(timestamp) {
    if (!timestamp) return "—";
    return new Date(Number(timestamp)).toLocaleDateString(undefined, {
      day: "2-digit",
      month: "short",
      year: "numeric"
    });
  }

  function loanStatus(loan) {
    if (loan.returned) return `<span class="badge badge-muted">Returned</span>`;
    return loan.overdue
      ? `<span class="badge badge-red">Overdue</span>`
      : `<span class="badge badge-green">On loan</span>`;
  }

  function loanRows(loans, includeReturnAction) {
    if (!loans.length) {
      return `<tr><td colspan="${includeReturnAction ? 6 : 7}" class="muted">No borrowing records to show.</td></tr>`;
    }
    return loans.map((loan) => `
      <tr>
        <td><strong>${esc(loan.title)}</strong><br><small class="muted">#${loan.bookID}</small></td>
        <td>${esc(loan.rackCode)} · ${esc(loan.shelfNumber)}</td>
        <td>${formatDate(loan.issueDate)}</td>
        <td>${formatDate(loan.dueDate)}</td>
        ${includeReturnAction ? "" : `<td>${loan.returned ? formatDate(loan.returnDate) : "—"}</td><td>${loan.fine ? `Rs. ${loan.fine}` : "—"}</td>`}
        <td>${loanStatus(loan)}</td>
        ${includeReturnAction ? `<td><button class="btn btn-outline btn-sm" data-self-return="${loan.bookID}">Return</button></td>` : ""}
      </tr>
    `).join("");
  }

  async function renderStudentDashboard() {
    const [summary, loans] = await Promise.all([
      LibraryAPI.getStudentDashboard(),
      LibraryAPI.getStudentLoans()
    ]);
    document.getElementById("studentWelcomeTitle").textContent = `Welcome, ${summary.studentName}`;
    document.getElementById("studentKpis").innerHTML = `
      <div class="kpi-card accent-green"><span class="kpi-label">Active loans</span><span class="kpi-value">${summary.activeLoans}</span><span class="kpi-sub">Books currently borrowed</span></div>
      <div class="kpi-card accent-navy"><span class="kpi-label">Total borrows</span><span class="kpi-value">${summary.totalBorrows}</span><span class="kpi-sub">Across your library history</span></div>
      <div class="kpi-card accent-yellow"><span class="kpi-label">Overdue</span><span class="kpi-value">${summary.overdueLoans}</span><span class="kpi-sub">Please return these books</span></div>
      <div class="kpi-card accent-navy"><span class="kpi-label">Fines</span><span class="kpi-value">Rs. ${summary.fines}</span><span class="kpi-sub">Recorded overdue charges</span></div>
    `;
    document.getElementById("studentDashboardLoans").innerHTML =
      loans.loans.length ? loanRows(loans.loans, true) : `<tr><td colspan="6" class="muted">You have no active loans yet. Browse the visual library to get started.</td></tr>`;
  }

  async function renderStudentLoans() {
    const [loans, requests] = await Promise.all([
      LibraryAPI.getStudentLoans(),
      LibraryAPI.getStudentRequests()
    ]);
    document.getElementById("activeLoanCount").textContent = `${loans.loans.length} active`;
    document.getElementById("myLoansTable").innerHTML = loanRows(loans.loans, true);
    const tbody = document.getElementById("myRequestsTable");
    tbody.innerHTML = requests.requests.length
      ? requests.requests.map((request) => `
        <tr><td><strong>${esc(request.title)}</strong><br><small class="muted">#${request.bookID}</small></td>
        <td>${esc(request.subject)}</td><td>${request.position}</td><td>${esc(request.requestedAt)}</td></tr>
      `).join("")
      : `<tr><td colspan="4" class="muted">You have no pending requests.</td></tr>`;
  }

  async function renderStudentHistory() {
    const result = await LibraryAPI.getStudentHistory();
    document.getElementById("borrowHistoryTable").innerHTML = loanRows(result.loans, false);
  }

  async function renderProfile() {
    const profileDetails = document.getElementById("studentProfileDetails");
    const isAdmin = state.portal === "admin";
    const summary = isAdmin ? null : await LibraryAPI.getStudentDashboard();
    const profileName = isAdmin ? "Administrator" : summary.studentName;
    const metrics = isAdmin
      ? [
          { label: "Role", value: "Administrator", note: "Library staff account" },
          { label: "Portal", value: "Admin portal", note: "Management workspace" },
          { label: "Access", value: "Library-wide", note: "Catalog and circulation" }
        ]
      : [
          { label: "Active loans", value: summary.activeLoans, note: "Currently checked out" },
          { label: "Total borrows", value: summary.totalBorrows, note: "Lifetime borrowing activity" },
          { label: "Recorded fines", value: `Rs. ${summary.fines}`, note: "Overdue charges on record" }
        ];

    profileDetails.innerHTML = `
      <div class="profile-layout">
        <section class="profile-identity-panel" aria-label="Profile identity">
          <div class="profile-avatar-large" aria-hidden="true">
            ${esc(profileName.charAt(0).toUpperCase())}
          </div>
          <span class="profile-kicker">${isAdmin ? "ADMIN ACCOUNT" : "STUDENT ACCOUNT"}</span>
          <h3>${esc(profileName)}</h3>
          <p>${isAdmin ? "Library management account" : "Smart Library member"}</p>
          <div class="profile-id-block">
            <span>${isAdmin ? "ACCESS LEVEL" : "STUDENT ID"}</span>
            <strong>${isAdmin ? "Administrator" : esc(summary.studentID)}</strong>
          </div>
        </section>

        <section class="profile-activity-panel" aria-labelledby="profileActivityHeading">
          <div class="profile-section-heading">
            <div>
              <span class="profile-kicker">ACCOUNT OVERVIEW</span>
              <h3 id="profileActivityHeading">${isAdmin ? "Account access" : "Library activity"}</h3>
            </div>
            <span class="profile-role-chip">${isAdmin ? "Admin portal" : "Student portal"}</span>
          </div>
          <div class="profile-stats-grid">
            ${metrics.map((metric) => `
              <div class="profile-stat-card">
                <span class="profile-stat-label">${esc(metric.label)}</span>
                <strong class="profile-stat-value">${esc(metric.value)}</strong>
                <span class="profile-stat-note">${esc(metric.note)}</span>
              </div>
            `).join("")}
          </div>
          <p class="profile-footnote">
            <span class="profile-footnote-mark" aria-hidden="true">✓</span>
            ${isAdmin
              ? "Your account provides access to library management tools."
              : "Your borrowing summary updates as books are issued and returned."}
          </p>
        </section>
      </div>
    `;
  }

  async function renderStudents() {
    const result = await LibraryAPI.getStudents();
    const tbody = document.getElementById("adminStudentsTable");
    tbody.innerHTML = result.students.length
      ? result.students.map((student) => `
        <tr><td>#${student.studentID}</td><td><strong>${esc(student.name)}</strong></td>
        <td>${student.activeLoans}</td><td>${student.totalBorrows}</td>
        <td>${student.lastLogin ? formatDate(student.lastLogin) : "—"}</td></tr>
      `).join("")
      : `<tr><td colspan="5" class="muted">No student accounts have signed in yet.</td></tr>`;
  }

  // ---------------- 2. VISUAL LIBRARY ----------------
  async function renderVisualLibrary(extra = {}) {
    if (extra.filterSubject) {
      state.visualFilter = extra.filterSubject;
      document.getElementById("visualRackFilter").value = extra.filterSubject;
    }
    if (extra.highlightBookId) {
      state.highlightBookId = extra.highlightBookId;
    }

    const res = await LibraryAPI.getRacks(true);
    let racks = res.racks || [];
    if (state.visualFilter && state.visualFilter !== "all") {
      racks = racks.filter((r) => r.subject === state.visualFilter || r.rackCode === state.visualFilter);
    }

    const container = document.getElementById("visualRacksContainer");
    container.innerHTML = racks.map((r) =>
      VisualShelf.renderWoodenRack(r, {
        displayMode: state.displayMode,
        highlightBookId: state.highlightBookId,
        highlightQuery: state.highlightQuery,
        onInspectRack: true,
        canAddBook: state.portal === "admin"
      })
    ).join("");

    const targetEl = state.highlightBookId
      ? container.querySelector(`.book-slot-item[data-book-id="${state.highlightBookId}"]`)
      : container.querySelector(".book-slot-item.book-located");
    if (targetEl) {
      setTimeout(() => targetEl.scrollIntoView({ behavior: "smooth", block: "center" }), 120);
    }
  }

  // ---------------- 3. SUBJECT-WISE RACKS ----------------
  async function renderSubjectRacks() {
    const res = await LibraryAPI.getRacks(false);
    const racks = res.racks || [];
    document.getElementById("subjectRacksGrid").innerHTML = racks.map((r) => `
      <div class="rack-summary-card">
        <div class="rack-card-top">
          <div>
            <span class="badge badge-navy">${esc(r.rackCode)}</span>
            <h3 style="margin-top:6px;">${esc(r.subject)}</h3>
          </div>
          <span class="badge ${r.occupancyPercent >= 80 ? "badge-red" : "badge-green"}">${r.occupancyPercent}% Full</span>
          ${r.custom ? `<span class="badge badge-muted">Custom</span>` : ""}
        </div>

        <div class="rack-stats-grid">
          <div class="rack-stat-cell"><strong>${r.totalShelves} × ${r.shelfCapacity}</strong><span>Shelves / spaces</span></div>
          <div class="rack-stat-cell"><strong style="color:var(--sage-dark);">${r.occupiedSpaces}</strong><span>Occupied</span></div>
          <div class="rack-stat-cell"><strong style="color:#806331;">${r.availableSpaces}</strong><span>Free space</span></div>
        </div>

        ${VisualShelf.renderCapacityBar(r.occupiedSpaces, r.totalCapacity)}

        <div style="display:flex; justify-content:space-between; font-size:0.8rem; color:var(--text-muted);">
          <span>On shelf: <strong>${r.availableBooks}</strong></span>
          <span>Issued: <strong>${r.issuedBooks}</strong></span>
          <span>Total Cap: <strong>${r.totalCapacity}</strong></span>
        </div>

        <div style="display:flex; gap:8px;">
          <button class="btn btn-primary btn-sm" style="flex:1;" data-open-rack="${esc(r.rackCode)}">View rack</button>
          <button class="btn btn-outline btn-sm" data-open-visual="${esc(r.subject)}">Browse</button>
          ${r.custom && r.occupiedSpaces === 0 ? `<button class="btn btn-danger btn-sm" data-delete-rack="${esc(r.rackCode)}">Delete</button>` : ""}
        </div>
      </div>
    `).join("");
  }

  // ---------------- 4. RACK DETAILS ----------------
  async function renderRackDetails() {
    const sortBy = document.getElementById("rackDetailSortBy").value || "shelf";
    const sortOrder = document.getElementById("rackDetailSortOrder").value || "asc";
    const data = await LibraryAPI.getRack(state.selectedRackDetail, sortBy, sortOrder);
    if (!data.rack) return;

    const r = data.rack;
    document.getElementById("rackDetailStatsCard").innerHTML = `
      <div class="capacity-hero-stats">
        <div>
          <h2 style="margin:0; color:var(--navy-deep);">${esc(r.rackCode)} – ${esc(r.subject)}</h2>
          <p class="muted">${r.totalShelves} shelves × ${r.shelfCapacity} spaces per shelf</p>
        </div>
        <div style="display:flex; gap:8px; flex-wrap:wrap;">
          <span class="cap-pill navy">Capacity: ${r.totalCapacity}</span>
          <span class="cap-pill green">Occupied: ${r.occupiedSpaces} (${r.occupancyPercent}%)</span>
          <span class="cap-pill yellow">Free space: ${r.availableSpaces}</span>
        </div>
      </div>
      ${VisualShelf.renderCapacityBar(r.occupiedSpaces, r.totalCapacity)}
    `;

    document.getElementById("rackDetailVisualContainer").innerHTML = VisualShelf.renderWoodenRack(r, {
      displayMode: state.displayMode,
      highlightBookId: state.highlightBookId,
      onInspectRack: false,
      canAddBook: state.portal === "admin"
    });

    const books = data.sortedBooks || [];
    document.getElementById("rackDetailTableBody").innerHTML = books.length
      ? books.map((b) => `
        <tr>
          <td><code>#${b.bookID}</code></td>
          <td><strong>${esc(b.title)}</strong></td>
          <td>${esc(b.author)}</td>
          <td>${esc(b.shelfNumber)}</td>
          <td><span class="badge ${b.isAvailable ? "badge-green" : "badge-red"}">${b.isAvailable ? "Available" : "Issued"}</span></td>
          <td>
            <button class="btn btn-outline btn-sm" data-inspect-book="${b.bookID}">Details</button>
            <button class="btn btn-danger btn-sm admin-only" data-delete-book="${b.bookID}">Delete</button>
          </td>
        </tr>
      `).join("")
      : `<tr><td colspan="6" class="muted">No books in this rack yet.</td></tr>`;
  }

  // ---------------- 5. BOOK MANAGEMENT ----------------
  async function renderBookManagement() {
    const filter = document.getElementById("bmFilterSubject").value || "all";
    const sortBy = document.getElementById("bmSortBy").value || "id";
    const sortOrder = document.getElementById("bmSortOrder").value || "asc";

    const res = await LibraryAPI.getBooks(filter, sortBy, sortOrder);
    state.booksCache = res.books || [];

    document.getElementById("bmTableBody").innerHTML = state.booksCache.length
      ? state.booksCache.map((b) => `
        <tr>
          <td><code>#${b.bookID}</code></td>
          <td><strong>${esc(b.title)}</strong></td>
          <td>${esc(b.author)}</td>
          <td>${esc(b.rackCode)} • ${esc(b.shelfNumber)}<br><small class="muted">${esc(b.subject)}</small></td>
          <td><span class="badge ${b.isAvailable ? "badge-green" : "badge-red"}">${b.isAvailable ? "Available" : "Issued"}</span></td>
          <td style="white-space:nowrap;">
            <button class="btn btn-outline btn-sm" data-edit-book="${b.bookID}">Edit</button>
            <button class="btn btn-outline btn-sm" data-locate-book="${b.bookID}" data-locate-subj="${esc(b.subject)}">Locate</button>
            <button class="btn btn-danger btn-sm admin-only" data-delete-book="${b.bookID}">Delete</button>
          </td>
        </tr>
      `).join("")
      : `<tr><td colspan="6" class="muted">No books match this filter.</td></tr>`;
  }

  function resetBookForm() {
    document.getElementById("bmMode").value = "add";
    document.getElementById("bookFormHeading").textContent = "Add a book";
    document.getElementById("bmSubmitBtn").textContent = "Save book";
    document.getElementById("bmBookID").disabled = false;
    document.getElementById("bookManageForm").reset();
    updateCapacityHint("bmSubject", "bmShelf", "bmCapacityHint");
  }

  // ---------------- 6. SEARCH BOOKS ----------------
  async function renderSearchPage(extra = {}) {
    if (extra.query !== undefined) {
      document.getElementById("searchQueryInput").value = extra.query;
    }
    const q = document.getElementById("searchQueryInput").value.trim();
    const mode = document.getElementById("searchModeSelect").value;
    const subject = document.getElementById("searchSubjectSelect").value || "all";
    const sortBy = document.getElementById("searchSortSelect").value || "title";

    const res = await LibraryAPI.searchBooks(q, mode, subject, sortBy, "asc");

    const items = res.results || [];
    if (q && items.length === 1) {
      state.highlightQuery = "";
      state.highlightBookId = items[0].bookID;
      await navigateTo("visual-library", {
        filterSubject: items[0].subject,
        highlightBookId: items[0].bookID
      });
      return;
    }

    document.getElementById("searchResultsGrid").innerHTML = items.length
      ? items.map((b) => `
        <div class="search-result-card">
          <div class="search-result-top">
            <span class="badge badge-navy">${esc(b.rackCode)} • ${esc(b.shelfNumber)}</span>
            <span class="badge ${b.isAvailable ? "badge-green" : "badge-red"}">${b.isAvailable ? "Available" : "Issued"}</span>
          </div>
          <h3>${esc(b.title)}</h3>
          <div class="muted">by ${esc(b.author)} • ID: <code>#${b.bookID}</code></div>
          <div style="font-size:0.82rem;">Subject: <strong>${esc(b.subject)}</strong></div>
          ${!b.isAvailable ? `<div style="font-size:0.8rem; color:var(--danger);">Issued to: ${esc(b.issuedTo)}</div>` : ""}
          <div style="display:flex; gap:8px; margin-top:auto; padding-top:6px;">
            <button class="btn btn-primary btn-sm" style="flex:1;" data-locate-book="${b.bookID}" data-locate-subj="${esc(b.subject)}">Locate on shelf</button>
            <button class="btn btn-outline btn-sm" data-inspect-book="${b.bookID}">Details</button>
          </div>
        </div>
      `).join("")
      : `<div class="card"><p class="muted">No books matched your search query.</p></div>`;
  }

  // ---------------- 7. ISSUE & RETURN ----------------
  async function renderCirculation() {
    const data = await LibraryAPI.getCirculation();
    const avail = data.availableBooks || [];
    const issued = data.issuedBooks || [];

    const availSel = document.getElementById("issueBookSelect");
    availSel.innerHTML = `<option value="">-- Choose an available book --</option>` +
      avail.map((b) => `<option value="${b.bookID}">#${b.bookID} — ${esc(b.title)} (${esc(b.rackCode)})</option>`).join("");

    const retSel = document.getElementById("returnBookSelect");
    retSel.innerHTML = `<option value="">-- Choose an issued book --</option>` +
      issued.map((b) => `<option value="${b.bookID}">#${b.bookID} — ${esc(b.title)} (${esc(b.issuedTo)})</option>`).join("");

    document.getElementById("queueListContainer").innerHTML =
      DsaVisualizer.renderQueue(data.issueQueue, state.portal === "admin");

    document.getElementById("issuedBooksTableBody").innerHTML = issued.length
      ? issued.map((b) => `
        <tr>
          <td><code>#${b.bookID}</code></td>
          <td><strong>${esc(b.title)}</strong></td>
          <td>${esc(b.rackCode)} • ${esc(b.shelfNumber)}</td>
          <td>${esc(b.issuedTo)}<br><small class="muted">${esc(b.issueDate)}</small></td>
          <td><button class="btn btn-sage btn-sm" data-quick-return="${b.bookID}">Return</button></td>
        </tr>
      `).join("")
      : `<tr><td colspan="5" class="muted">All books are currently available on shelves.</td></tr>`;
  }

  async function renderStudentRequests() {
    const data = await LibraryAPI.getBooks("all", "title", "asc");
    const select = document.getElementById("studentRequestBookSelect");
    select.innerHTML = `<option value="">Choose a book</option>` +
      (data.books || []).map((book) =>
        `<option value="${book.bookID}">#${book.bookID} — ${esc(book.title)} (${book.isAvailable ? "Available" : "Reserve"} · ${esc(book.rackCode)})</option>`
      ).join("");
    if (state.requestBookId) {
      select.value = String(state.requestBookId);
      document.getElementById("queueBookIdInput").value = state.requestBookId;
      state.requestBookId = "";
    }
  }

  // ---------------- LIBRARY STATISTICS ----------------
  async function renderStatistics() {
    const data = await LibraryAPI.getStatistics();
    document.getElementById("statsKpiGrid").innerHTML = `
      <div class="kpi-card accent-navy"><span class="kpi-label">Total Capacity</span><span class="kpi-value">${data.totalCapacity}</span></div>
      <div class="kpi-card accent-green"><span class="kpi-label">Occupied Spaces</span><span class="kpi-value">${data.occupiedSpaces}</span></div>
      <div class="kpi-card accent-yellow"><span class="kpi-label">Free Spaces</span><span class="kpi-value">${data.remainingSpaces}</span></div>
      <div class="kpi-card accent-navy"><span class="kpi-label">Occupancy Rate</span><span class="kpi-value">${data.occupancyPercent}%</span></div>
    `;
    document.getElementById("statsBarChart").innerHTML = LibraryCharts.renderRackStackedBarChart(data.racks || []);
    document.getElementById("statsDonutChart").innerHTML = LibraryCharts.renderAvailabilityDonut(data);
    document.getElementById("statsHeatmap").innerHTML = LibraryCharts.renderShelfHeatmap(data.racks || []);
  }

  // ---------------- 10. SETTINGS ----------------
  async function renderSettings() {
    const s = await LibraryAPI.getSettings();
    document.getElementById("setShelvesPerRack").value = s.shelvesPerRack;
    document.getElementById("setShelfCapacity").value = s.shelfCapacity;
    document.getElementById("settingsComputedSummary").innerHTML = `
      <strong>Default Rack Geometry:</strong> ${s.shelvesPerRack} shelves × ${s.shelfCapacity} books/shelf =
      <strong>${s.rackCapacity} books/rack</strong> (${s.totalLibraryCapacity} total library slots across ${s.totalRacks} collections).
      <br><span class="muted">Minimum allowed right now based on placed books: ${s.minShelvesAllowed} shelves, ${s.minShelfCapacityAllowed} books/shelf.</span>
    `;

    document.getElementById("settingsDiagnostics").innerHTML = `
      <div class="diag-row"><span>Books in catalog</span><strong>${s.totalBooksInMemory}</strong></div>
      <div class="diag-row"><span>Catalog Persistence File</span><code>${esc(s.booksDbPath)}</code></div>
      <div class="diag-row"><span>Geometry Config File</span><code>${esc(s.configFilePath)}</code></div>
    `;
  }

  // ---------------- MODALS ----------------
  async function openBookDetailModal(bookID) {
    const res = await LibraryAPI.searchBooks(String(bookID), "id", "all", "id", "asc");
    const book = (res.results || [])[0];
    if (!book) {
      showToast(`Book #${bookID} not found.`, "error");
      return;
    }

    document.getElementById("modalBookTitle").textContent = `${book.title} (#${book.bookID})`;
    document.getElementById("modalBookBody").innerHTML = `
      <div style="display:flex; flex-direction:column; gap:8px;">
        <div class="diag-row"><span>Book ID</span><code>#${book.bookID}</code></div>
        <div class="diag-row"><span>Author</span><strong>${esc(book.author)}</strong></div>
        <div class="diag-row"><span>Subject / Rack</span><strong>${esc(book.rackCode)} – ${esc(book.subject)}</strong></div>
        <div class="diag-row"><span>Shelf Location</span><strong>${esc(book.shelfNumber)}</strong></div>
        <div class="diag-row"><span>Status</span><span class="badge ${book.isAvailable ? "badge-green" : "badge-red"}">${book.isAvailable ? "Available on Shelf" : "Issued"}</span></div>
      </div>
    `;

    const actions = document.getElementById("modalBookActions");
    actions.innerHTML = "";

    const locateBtn = document.createElement("button");
    locateBtn.className = "btn btn-outline btn-sm";
    locateBtn.textContent = "Locate on Shelf";
    locateBtn.onclick = () => {
      closeBookDetailModal();
      state.highlightQuery = "";
      state.highlightBookId = book.bookID;
      navigateTo("visual-library", { filterSubject: book.subject, highlightBookId: book.bookID });
    };
    actions.appendChild(locateBtn);

    if (state.portal === "student") {
      const requestBtn = document.createElement("button");
      requestBtn.className = "btn btn-primary btn-sm";
      requestBtn.textContent = book.isAvailable ? "Borrow this book" : "Reserve this book";
      requestBtn.onclick = async () => {
        try {
          const result = book.isAvailable
            ? await LibraryAPI.issueSelf(book.bookID)
            : await LibraryAPI.enqueueRequest(book.bookID);
          showToast(result.message, "success");
          closeBookDetailModal();
          await renderCurrentPage();
        } catch (err) {
          showToast(err.message, "error");
        }
      };
      actions.appendChild(requestBtn);
    } else if (state.portal === "admin" && book.isAvailable) {
      const issueBtn = document.createElement("button");
      issueBtn.className = "btn btn-primary btn-sm";
      issueBtn.textContent = "Issue Book";
      issueBtn.onclick = async () => {
        const studentID = Number(prompt(`Enter the student's ID for "${book.title}":`));
        if (!Number.isInteger(studentID) || studentID <= 0) return;
        const borrower = prompt("Enter the student's full name:");
        if (!borrower) return;
        try {
          const r = await LibraryAPI.issueBook(book.bookID, borrower, studentID);
          showToast(r.message, "success");
          closeBookDetailModal();
          await renderCurrentPage();
        } catch (err) {
          showToast(err.message, "error");
        }
      };
      actions.appendChild(issueBtn);
    } else if (state.portal === "admin") {
      const retBtn = document.createElement("button");
      retBtn.className = "btn btn-sage btn-sm";
      retBtn.textContent = "Return Book";
      retBtn.onclick = async () => {
        try {
          const r = await LibraryAPI.returnBook(book.bookID);
          showToast(r.message, "success");
          closeBookDetailModal();
          await renderCurrentPage();
        } catch (err) {
          showToast(err.message, "error");
        }
      };
      actions.appendChild(retBtn);
    }

    if (state.portal === "admin") {
      const delBtn = document.createElement("button");
      delBtn.className = "btn btn-danger btn-sm";
      delBtn.textContent = "Delete book";
      delBtn.onclick = async () => {
        if (!confirm(`Delete "${book.title}" (#${book.bookID}) from the catalog?`)) return;
        try {
          const r = await LibraryAPI.deleteBook(book.bookID);
          showToast(r.message, "success");
          closeBookDetailModal();
          await renderCurrentPage();
        } catch (err) {
          showToast(err.message, "error");
        }
      };
      actions.appendChild(delBtn);
    }

    document.getElementById("bookDetailModal").classList.remove("hidden");
  }

  function closeBookDetailModal() {
    document.getElementById("bookDetailModal").classList.add("hidden");
  }

  function openAddBookModal(prefillSubject = null, prefillShelf = null) {
    document.getElementById("modalAddBookForm").reset();
    if (prefillSubject) document.getElementById("mAddSubject").value = prefillSubject;
    if (prefillShelf) document.getElementById("mAddShelf").value = prefillShelf;
    updateCapacityHint("mAddSubject", "mAddShelf", "mAddCapacityHint");
    document.getElementById("addBookModal").classList.remove("hidden");
  }

  function closeAddBookModal() {
    document.getElementById("addBookModal").classList.add("hidden");
  }

  // ---------------- EVENT BINDINGS ----------------
  function bindEvents() {
    document.querySelectorAll("[data-login-tab]").forEach((button) => {
      button.addEventListener("click", () => {
        const role = button.dataset.loginTab;
        document.querySelectorAll("[data-login-tab]").forEach((tab) =>
          tab.classList.toggle("active", tab.dataset.loginTab === role));
        document.getElementById("studentLoginForm").classList.toggle("hidden", role !== "student");
        document.getElementById("adminLoginForm").classList.toggle("hidden", role !== "admin");
      });
    });

    document.getElementById("studentLoginForm").addEventListener("submit", async (event) => {
      event.preventDefault();
      const studentID = Number(document.getElementById("loginStudentID").value);
      const name = document.getElementById("loginStudentName").value.trim();
      try {
        const result = await LibraryAPI.loginStudent(studentID, name);
        await activateSession(result);
      } catch (error) {
        showToast(error.message, "error");
      }
    });

    document.getElementById("adminLoginForm").addEventListener("submit", async (event) => {
      event.preventDefault();
      const password = document.getElementById("loginAdminPassword").value;
      try {
        const result = await LibraryAPI.loginAdmin(password);
        document.getElementById("loginAdminPassword").value = "";
        await activateSession(result);
      } catch (error) {
        showToast(error.message, "error");
      }
    });

    document.getElementById("logoutBtn").addEventListener("click", async () => {
      try {
        await LibraryAPI.logout();
      } catch (error) {
        showToast(error.message, "error");
      }
      showLogin();
    });

    document.querySelectorAll(".nav-item").forEach((btn) => {
      btn.addEventListener("click", () => navigateTo(btn.dataset.page));
    });

    document.getElementById("mobileMenuBtn").addEventListener("click", () => {
      document.getElementById("sidebar").classList.toggle("open");
    });
    document.getElementById("topbarProfileBtn").addEventListener("click", () => {
      navigateTo("profile");
    });

    document.getElementById("openAddBookModalBtn").addEventListener("click", () => openAddBookModal());
    document.getElementById("closeAddBookModal").addEventListener("click", closeAddBookModal);
    document.getElementById("cancelAddBookModal").addEventListener("click", closeAddBookModal);
    document.getElementById("closeBookDetailModal").addEventListener("click", closeBookDetailModal);

    document.getElementById("createRackForm").addEventListener("submit", async (event) => {
      event.preventDefault();
      const payload = {
        rackCode: document.getElementById("newRackCode").value.trim(),
        subject: document.getElementById("newRackSubject").value.trim(),
        shelves: Number(document.getElementById("newRackShelves").value),
        shelfCapacity: Number(document.getElementById("newRackCapacity").value)
      };
      try {
        const result = await LibraryAPI.addRack(payload);
        showToast(result.message, "success");
        event.target.reset();
        await renderCurrentPage();
      } catch (error) {
        showToast(error.message, "error");
      }
    });

    // Quick topbar search
    const runQuickSearch = () => {
      const q = document.getElementById("quickSearchInput").value.trim();
      navigateTo("search-books", { query: q });
    };
    document.getElementById("quickSearchBtn").addEventListener("click", runQuickSearch);
    document.getElementById("quickSearchInput").addEventListener("keydown", (e) => {
      if (e.key === "Enter") runQuickSearch();
    });

    // Global Undo buttons
    const handleUndo = async () => {
      try {
        const res = await LibraryAPI.undoLast();
        showToast(res.message, "success");
        await renderCurrentPage();
      } catch (err) {
        showToast(err.message, "error");
      }
    };
    document.getElementById("undoTopBtn").addEventListener("click", handleUndo);
    document.getElementById("dashUndoBtn").addEventListener("click", handleUndo);

    // Visual Library controls
    document.getElementById("visualRackFilter").addEventListener("change", (e) => {
      state.visualFilter = e.target.value;
      renderVisualLibrary();
    });
    document.getElementById("visualHighlightBtn").addEventListener("click", async () => {
      const query = document.getElementById("visualHighlightInput").value.trim();
      if (/^\d+$/.test(query)) {
        try {
          const result = await LibraryAPI.searchBooks(query, "id", "all", "id", "asc");
          const book = (result.results || [])[0];
          if (!book) {
            showToast(`Book #${query} was not found.`, "error");
            return;
          }
          state.highlightQuery = "";
          state.highlightBookId = book.bookID;
          await navigateTo("visual-library", {
            filterSubject: book.subject,
            highlightBookId: book.bookID
          });
        } catch (err) {
          showToast(err.message, "error");
        }
        return;
      }

      state.highlightBookId = null;
      state.highlightQuery = query;
      renderVisualLibrary();
    });
    document.getElementById("visualClearHighlightBtn").addEventListener("click", () => {
      state.highlightBookId = null;
      state.highlightQuery = "";
      document.getElementById("visualHighlightInput").value = "";
      renderVisualLibrary();
    });

    // Rack Details controls
    document.getElementById("rackDetailSelect").addEventListener("change", (e) => {
      state.selectedRackDetail = e.target.value;
      renderRackDetails();
    });
    document.getElementById("rackDetailSortBy").addEventListener("change", renderRackDetails);
    document.getElementById("rackDetailSortOrder").addEventListener("change", renderRackDetails);
    document.getElementById("rackDetailAddBookBtn").addEventListener("click", () => {
      const rack = state.racks.find((r) => r.rackCode === state.selectedRackDetail);
      openAddBookModal(rack ? rack.subject : null);
    });

    // Book Management Form
    document.getElementById("bmSubject").addEventListener("change", () => {
      updateShelfOptions("bmSubject", "bmShelf");
      updateCapacityHint("bmSubject", "bmShelf", "bmCapacityHint");
    });
    document.getElementById("bmShelf").addEventListener("change", () =>
      updateCapacityHint("bmSubject", "bmShelf", "bmCapacityHint"));
    document.getElementById("mAddSubject").addEventListener("change", () => {
      updateShelfOptions("mAddSubject", "mAddShelf");
      updateCapacityHint("mAddSubject", "mAddShelf", "mAddCapacityHint");
    });
    document.getElementById("mAddShelf").addEventListener("change", () =>
      updateCapacityHint("mAddSubject", "mAddShelf", "mAddCapacityHint"));

    document.getElementById("bmResetBtn").addEventListener("click", resetBookForm);
    document.getElementById("bmFilterSubject").addEventListener("change", renderBookManagement);
    document.getElementById("bmSortBy").addEventListener("change", renderBookManagement);
    document.getElementById("bmSortOrder").addEventListener("change", renderBookManagement);

    document.getElementById("bookManageForm").addEventListener("submit", async (e) => {
      e.preventDefault();
      const mode = document.getElementById("bmMode").value;
      const payload = {
        bookID: Number(document.getElementById("bmBookID").value),
        title: document.getElementById("bmTitle").value.trim(),
        author: document.getElementById("bmAuthor").value.trim(),
        subject: document.getElementById("bmSubject").value,
        shelfNumber: document.getElementById("bmShelf").value,
      };
      try {
        const res = mode === "edit"
          ? await LibraryAPI.updateBook(payload)
          : await LibraryAPI.addBook(payload);
        showToast(res.message, "success");
        resetBookForm();
        await renderCurrentPage();
      } catch (err) {
        showToast(err.message, "error");
      }
    });

    document.getElementById("modalAddBookForm").addEventListener("submit", async (e) => {
      e.preventDefault();
      const payload = {
        bookID: Number(document.getElementById("mAddBookID").value),
        title: document.getElementById("mAddTitle").value.trim(),
        author: document.getElementById("mAddAuthor").value.trim(),
        subject: document.getElementById("mAddSubject").value,
        shelfNumber: document.getElementById("mAddShelf").value,
      };
      try {
        const res = await LibraryAPI.addBook(payload);
        showToast(res.message, "success");
        closeAddBookModal();
        await renderCurrentPage();
      } catch (err) {
        showToast(err.message, "error");
      }
    });

    // Search form
    document.getElementById("searchBooksForm").addEventListener("submit", (e) => {
      e.preventDefault();
      renderSearchPage();
    });

    // Circulation forms
    document.getElementById("issueBookSelect").addEventListener("change", (e) => {
      if (e.target.value) document.getElementById("issueBookIdInput").value = e.target.value;
    });
    document.getElementById("returnBookSelect").addEventListener("change", (e) => {
      if (e.target.value) document.getElementById("returnBookIdInput").value = e.target.value;
    });

    document.getElementById("issueBookForm").addEventListener("submit", async (e) => {
      e.preventDefault();
      const bookID = Number(document.getElementById("issueBookIdInput").value);
      const studentID = Number(document.getElementById("issueStudentIdInput").value);
      const borrower = document.getElementById("issueBorrowerInput").value.trim();
      try {
        const res = await LibraryAPI.issueBook(bookID, borrower, studentID);
        showToast(res.message, "success");
        e.target.reset();
        await renderCirculation();
      } catch (err) {
        showToast(err.message, "error");
      }
    });

    document.getElementById("returnBookForm").addEventListener("submit", async (e) => {
      e.preventDefault();
      const bookID = Number(document.getElementById("returnBookIdInput").value);
      try {
        const res = await LibraryAPI.returnBook(bookID);
        showToast(res.message, "success");
        e.target.reset();
        await renderCirculation();
      } catch (err) {
        showToast(err.message, "error");
      }
    });

    document.getElementById("enqueueRequestForm").addEventListener("submit", async (e) => {
      e.preventDefault();
      const bookID = Number(document.getElementById("queueBookIdInput").value);
      try {
        const res = await LibraryAPI.enqueueRequest(bookID);
        showToast(res.message, "success");
        e.target.reset();
        await renderCurrentPage();
      } catch (err) {
        showToast(err.message, "error");
      }
    });

    document.getElementById("queueListContainer").addEventListener("click", async (e) => {
      const actionButton = e.target.closest("[data-resolve-request]");
      if (!actionButton) return;
      try {
        const result = await LibraryAPI.resolveRequest(
          Number(actionButton.dataset.requestId),
          actionButton.dataset.resolveRequest
        );
        showToast(result.message, "success");
        await renderCurrentPage();
      } catch (err) {
        showToast(err.message, "error");
      }
    });

    document.getElementById("studentRequestBookSelect").addEventListener("change", (e) => {
      if (e.target.value) document.getElementById("queueBookIdInput").value = e.target.value;
    });

    // Settings
    document.getElementById("settingsForm").addEventListener("submit", async (e) => {
      e.preventDefault();
      const shelves = Number(document.getElementById("setShelvesPerRack").value);
      const cap = Number(document.getElementById("setShelfCapacity").value);
      try {
        const res = await LibraryAPI.saveSettings(shelves, cap);
        showToast(res.message, "success");
        await renderCurrentPage();
      } catch (err) {
        showToast(err.message, "error");
      }
    });

    document.getElementById("resetSampleBtn").addEventListener("click", async () => {
      if (!confirm("Reset library database to initial university sample catalog?")) return;
      try {
        const res = await LibraryAPI.resetSampleData();
        showToast(res.message, "success");
        await renderCurrentPage();
      } catch (err) {
        showToast(err.message, "error");
      }
    });

    // Delegated click handlers across dynamically rendered shelves, tables, and cards
    document.getElementById("contentViewport").addEventListener("click", async (e) => {
      const gotoBtn = e.target.closest("[data-goto]");
      if (gotoBtn) return navigateTo(gotoBtn.dataset.goto);

      const openRackBtn = e.target.closest("[data-open-rack]");
      if (openRackBtn) {
        const rackCode = openRackBtn.dataset.openRack;
        const rack = state.racks.find((item) => item.rackCode === rackCode);
        if (state.portal === "student") {
          return navigateTo("visual-library", { filterSubject: rack ? rack.subject : "all" });
        }
        state.selectedRackDetail = rackCode;
        return navigateTo("rack-details");
      }

      const openVisualBtn = e.target.closest("[data-open-visual]");
      if (openVisualBtn) {
        return navigateTo("visual-library", { filterSubject: openVisualBtn.dataset.openVisual });
      }

      const bookEl = e.target.closest(".book-slot-item[data-book-id]");
      if (bookEl) {
        return openBookDetailModal(Number(bookEl.dataset.bookId));
      }

      const emptySlot = e.target.closest(".empty-slot-item[data-empty-rack]");
      if (emptySlot && state.portal === "admin") {
        return openAddBookModal(emptySlot.dataset.emptyRack, emptySlot.dataset.emptyShelf);
      }

      const inspectBtn = e.target.closest("[data-inspect-book]");
      if (inspectBtn) {
        return openBookDetailModal(Number(inspectBtn.dataset.inspectBook));
      }

      const locateBtn = e.target.closest("[data-locate-book]");
      if (locateBtn) {
        state.highlightBookId = Number(locateBtn.dataset.locateBook);
        state.highlightQuery = "";
        return navigateTo("visual-library", {
          filterSubject: locateBtn.dataset.locateSubj || "all",
          highlightBookId: state.highlightBookId
        });
      }

      const requestBtn = e.target.closest("[data-request-book]");
      if (requestBtn && state.portal === "student") {
        state.requestBookId = Number(requestBtn.dataset.requestBook);
        return navigateTo("student-requests");
      }

      const deleteBtn = e.target.closest("[data-delete-book]");
      if (deleteBtn) {
        const id = Number(deleteBtn.dataset.deleteBook);
        if (!confirm(`Delete book #${id} from the catalog?`)) return;
        try {
          const r = await LibraryAPI.deleteBook(id);
          showToast(r.message, "success");
          await renderCurrentPage();
        } catch (err) {
          showToast(err.message, "error");
        }
        return;
      }

      const deleteRackBtn = e.target.closest("[data-delete-rack]");
      if (deleteRackBtn) {
        const rackCode = deleteRackBtn.dataset.deleteRack;
        if (!confirm(`Delete empty rack ${rackCode}?`)) return;
        try {
          const result = await LibraryAPI.deleteRack(rackCode);
          showToast(result.message, "success");
          await renderCurrentPage();
        } catch (error) {
          showToast(error.message, "error");
        }
        return;
      }

      const editBtn = e.target.closest("[data-edit-book]");
      if (editBtn) {
        const id = Number(editBtn.dataset.editBook);
        const book = state.booksCache.find((b) => b.bookID === id);
        if (!book) return;
        document.getElementById("bmMode").value = "edit";
        document.getElementById("bookFormHeading").textContent = `Edit Book #${book.bookID}`;
        document.getElementById("bmSubmitBtn").textContent = "Save changes";
        document.getElementById("bmBookID").value = book.bookID;
        document.getElementById("bmBookID").disabled = true;
        document.getElementById("bmTitle").value = book.title;
        document.getElementById("bmAuthor").value = book.author;
        document.getElementById("bmSubject").value = book.subject;
        document.getElementById("bmShelf").value = book.shelfNumber;
        updateCapacityHint("bmSubject", "bmShelf", "bmCapacityHint");
        window.scrollTo({ top: 0, behavior: "smooth" });
        return;
      }

      const retBtn = e.target.closest("[data-quick-return]");
      if (retBtn) {
        try {
          const r = await LibraryAPI.returnBook(Number(retBtn.dataset.quickReturn));
          showToast(r.message, "success");
          await renderCirculation();
        } catch (err) {
          showToast(err.message, "error");
        }
        return;
      }

      const selfReturnBtn = e.target.closest("[data-self-return]");
      if (selfReturnBtn) {
        try {
          const result = await LibraryAPI.returnSelf(Number(selfReturnBtn.dataset.selfReturn));
          showToast(result.message, "success");
          await renderCurrentPage();
        } catch (error) {
          showToast(error.message, "error");
        }
        return;
      }

    });
  }

  async function init() {
    bindEvents();
    await checkBackendHealth();
    try {
      const user = await LibraryAPI.me();
      if (user.role === "student" || user.role === "admin") {
        await activateSession(user);
      } else {
        showLogin();
      }
    } catch (error) {
      showLogin();
      showToast(error.message, "error");
    }
  }

  document.addEventListener("DOMContentLoaded", init);
})();
