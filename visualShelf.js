/**
 * VisualShelf Renderer
 * Renders library shelves and book locations.
 */
const VisualShelf = (() => {
  const spinePalette = [
    "#536848", "#40523A", "#667853", "#4B6045",
    "#6A7550", "#3E5445", "#5D6A45", "#4A604F"
  ];

  function escHtml(str) {
    return String(str ?? "")
      .replace(/&/g, "&amp;")
      .replace(/</g, "&lt;")
      .replace(/>/g, "&gt;")
      .replace(/"/g, "&quot;");
  }

  function renderCapacityBar(occupied, capacity, small = false) {
    const pct = capacity > 0 ? Math.min(100, Math.round((occupied / capacity) * 1000) / 10) : 0;
    return `
      <div class="capacity-bar-track ${small ? "sm" : ""}" title="Occupied: ${occupied} | Free: ${Math.max(0, capacity - occupied)}">
        <div class="capacity-bar-occupied" style="width:${pct}%"></div>
        <div class="capacity-bar-available"></div>
      </div>
    `;
  }

  function computeBookHeight(bookID) {
    const heights = [104, 112, 108, 116, 106, 114, 110, 118];
    return heights[Math.abs(Number(bookID) || 0) % heights.length];
  }

  function computeSpineColor(bookID) {
    const id = Math.abs(Number(bookID) || 0);
    return spinePalette[id % spinePalette.length];
  }

  function renderWoodenRack(rack, options = {}) {
    const {
      displayMode = "spine",     // "spine" | "cover"
      highlightBookId = null,
      highlightQuery = "",
      onInspectRack = true,
      canAddBook = false
    } = options;

    const qLower = (highlightQuery || "").trim().toLowerCase();
    const cols = Math.max(1, Number(rack.shelfCapacity) || 10);

    let shelvesHtml = "";
    for (const shelf of rack.shelves || []) {
      const books = shelf.books || [];
      const emptyCount = Math.max(0, (shelf.capacity || cols) - books.length);

      let slotsHtml = "";
      for (const book of books) {
        const isHighlighted =
          (highlightBookId !== null && Number(book.bookID) === Number(highlightBookId)) ||
          (qLower && (
            book.title.toLowerCase().includes(qLower) ||
            book.author.toLowerCase().includes(qLower) ||
            String(book.bookID) === qLower
          ));

        const classes = ["book-slot-item"];
        if (!book.isAvailable) classes.push("is-issued");
        if (isHighlighted) classes.push("book-located");

        const bookHeight = computeBookHeight(book.bookID);
        const bookColor = computeSpineColor(book.bookID);
        const authorLine = displayMode === "cover"
          ? `<div class="book-cover-author">${escHtml(book.author)}</div>`
          : "";

        slotsHtml += `
          <div class="${classes.join(" ")}"
               data-book-id="${book.bookID}"
               style="--book-height:${bookHeight}px;--book-color:${bookColor}"
               title="#${book.bookID} — ${escHtml(book.title)} by ${escHtml(book.author)} (${book.isAvailable ? "Available" : "Issued to " + escHtml(book.issuedTo)})">
            ${!book.isAvailable ? `<span class="book-issued-ribbon">ISSUED</span>` : ""}
            <span class="book-spine-title">${escHtml(book.title)}</span>
            ${authorLine}
            <span class="book-id-chip">#${book.bookID}</span>
          </div>
        `;
      }

      for (let e = 0; e < emptyCount; e++) {
        slotsHtml += `
          <div class="empty-slot-item ${canAddBook ? "is-clickable" : ""}"
               ${canAddBook ? `data-empty-rack="${escHtml(rack.subject)}" data-empty-shelf="${escHtml(shelf.shelfNumber)}"` : ""}
               title="${canAddBook ? `Available space on ${escHtml(shelf.shelfNumber)} — Click to add a book` : `Available space on ${escHtml(shelf.shelfNumber)}`}">
            <span class="empty-slot-plus" aria-hidden="true">+</span>
          </div>
        `;
      }

      shelvesHtml += `
        <div class="shelf-unit">
          <div class="shelf-row-header">
            <span class="shelf-label-tag">${escHtml(shelf.shelfNumber)}</span>
            <span class="shelf-count-tag">Occupied: ${shelf.occupied}/${shelf.capacity} • Available: ${shelf.remaining}</span>
          </div>
          <div class="shelf-slots-row ${displayMode === "cover" ? "cover-mode" : ""}" style="--shelf-cols:${cols}">
            ${slotsHtml}
          </div>
          <div class="shelf-plank"></div>
        </div>
      `;
    }

    return `
      <article class="wooden-rack" id="visual-rack-${escHtml(rack.rackCode.replace(/\s+/g, "-"))}">
        <div class="rack-pediment">
          <div class="rack-pediment-title">
            <h3>${escHtml(rack.rackCode)} – ${escHtml(rack.subject)}</h3>
            <span class="rack-cpp-meta">${rack.totalShelves} shelves · ${rack.shelfCapacity} spaces per shelf</span>
          </div>
          <div class="rack-pediment-metrics">
            <span class="rack-metric-chip">Shelves: ${rack.totalShelves} × ${rack.shelfCapacity}</span>
            <span class="rack-metric-chip green">Occupied: ${rack.occupiedSpaces}</span>
            <span class="rack-metric-chip yellow">Free: ${rack.availableSpaces}</span>
            ${onInspectRack ? `<button class="btn btn-secondary btn-sm" data-open-rack="${escHtml(rack.rackCode)}">View rack</button>` : ""}
          </div>
        </div>

        <div class="rack-capacity-strip">
          <div class="rack-capacity-numbers">
            <span>Total Capacity: <strong>${rack.totalCapacity}</strong></span>
            <span>Occupied: <strong>${rack.occupiedSpaces}</strong></span>
            <span>Free spaces: <strong>${rack.availableSpaces}</strong></span>
            <span>Occupancy: <strong>${rack.occupancyPercent}%</strong></span>
            <span>On Shelf: <strong>${rack.availableBooks}</strong> | Issued: <strong>${rack.issuedBooks}</strong></span>
          </div>
          ${renderCapacityBar(rack.occupiedSpaces, rack.totalCapacity)}
        </div>

        <div class="rack-cabinet">
          ${shelvesHtml}
        </div>
      </article>
    `;
  }

  return {
    escHtml,
    renderCapacityBar,
    renderWoodenRack
  };
})();
