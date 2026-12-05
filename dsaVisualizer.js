/**
 * DSA Visualizer
 * Renders live C++ Singly Linked Lists, SVG Binary Search Tree with Search Path tracing,
 * FIFO Queue, LIFO Stack, and Merge Sort outputs.
 */
const DsaVisualizer = (() => {
  const esc = (s) => VisualShelf.escHtml(s);

  function renderLinkedListChain(chainData) {
    if (!chainData) return "<p class='muted'>No linked list loaded.</p>";
    const nodes = chainData.nodes || [];

    let html = `
      <div class="ll-head-box">
        <div>${esc(chainData.listName)}</div>
        <div>head = ${esc(chainData.headAddress)}</div>
        <div>(${chainData.nodeCount} nodes)</div>
      </div>
    `;

    for (const node of nodes) {
      html += `
        <span class="ll-arrow">→</span>
        <div class="ll-node-box" title="Memory Address: ${esc(node.address)}">
          <div class="ll-node-top">
            <span>ID #${node.bookID}</span>
            <span>${esc(node.shelfNumber)}</span>
          </div>
          <div class="ll-node-body">
            <div class="ll-node-title">${esc(node.title)}</div>
            <div class="muted" style="font-size:0.71rem;">addr: ${esc(node.address)}</div>
            <div style="margin-top:3px;">
              <span class="badge ${node.isAvailable ? "badge-green" : "badge-red"}">
                ${node.isAvailable ? "Available" : "Issued"}
              </span>
            </div>
          </div>
          <div class="ll-node-next">next → ${esc(node.nextAddress)}</div>
        </div>
      `;
    }

    html += `<span class="ll-arrow">→</span><div class="ll-null-box">NULL</div>`;
    return html;
  }

  function renderBstSvg(bstData, traceInfo) {
    if (!bstData || !bstData.root) {
      return "<p class='muted'>Binary Search Tree is currently empty.</p>";
    }

    const traceSet = new Set((traceInfo && traceInfo.path) || []);
    const targetId = traceInfo ? Number(traceInfo.targetID) : 0;

    // Assign (x, y) coordinates via inorder index & depth for clean non-overlapping SVG
    const positioned = [];
    const edges = [];
    let xCounter = 0;

    // Two-pass layout: pass 1 collects inorder X and depth Y; pass 2 links edges
    const posById = new Map();
    function pass1(node, depth) {
      if (!node) return;
      pass1(node.left, depth + 1);
      const x = 40 + xCounter * 50;
      const y = 38 + depth * 62;
      xCounter++;
      const entry = { x, y, node, depth };
      positioned.push(entry);
      posById.set(node.bookID, entry);
      pass1(node.right, depth + 1);
    }

    function pass2(node) {
      if (!node) return;
      const p = posById.get(node.bookID);
      if (node.left && posById.has(node.left.bookID)) {
        edges.push({ from: p, to: posById.get(node.left.bookID) });
        pass2(node.left);
      }
      if (node.right && posById.has(node.right.bookID)) {
        edges.push({ from: p, to: posById.get(node.right.bookID) });
        pass2(node.right);
      }
    }

    pass1(bstData.root, 0);
    pass2(bstData.root);

    const maxDepth = positioned.reduce((m, p) => Math.max(m, p.depth), 0);
    const width = Math.max(680, xCounter * 50 + 60);
    const height = Math.max(260, (maxDepth + 1) * 62 + 44);

    let svg = `<svg width="${width}" height="${height}" viewBox="0 0 ${width} ${height}" xmlns="http://www.w3.org/2000/svg">`;

    for (const e of edges) {
      const inTrace = traceSet.has(e.from.node.bookID) && traceSet.has(e.to.node.bookID);
      svg += `<line x1="${e.from.x}" y1="${e.from.y}" x2="${e.to.x}" y2="${e.to.y}"
        stroke="${inTrace ? "#A96143" : "#D8C9B9"}"
        stroke-width="${inTrace ? 3 : 1.6}" />`;
    }

    for (const p of positioned) {
      const id = p.node.bookID;
      const isTarget = targetId > 0 && id === targetId;
      const onPath = traceSet.has(id);

      let fill = "#5B4636";
      let stroke = "#B9956B";
      let textFill = "#FFFFFF";
      if (isTarget) {
        fill = "#E7C873";
        stroke = "#A96143";
        textFill = "#332820";
      } else if (onPath) {
        fill = "#536848";
        stroke = "#E7C873";
      }

      svg += `
        <g>
          <title>#${id} — ${esc(p.node.title)} (${esc(p.node.rackCode)})</title>
          <circle cx="${p.x}" cy="${p.y}" r="18" fill="${fill}" stroke="${stroke}" stroke-width="${onPath ? 3 : 1.8}" />
          <text x="${p.x}" y="${p.y + 4}" text-anchor="middle" font-family="Consolas, monospace" font-size="11" font-weight="700" fill="${textFill}">${id}</text>
        </g>
      `;
    }

    svg += "</svg>";
    return svg;
  }

  function renderQueue(queueData, showActions = false) {
    const items = (queueData && queueData.items) || [];
    if (items.length === 0) {
      return `<div class="muted" style="padding:8px;">No pending borrowing requests.</div>`;
    }
    return items.map((item, idx) => `
      ${idx > 0 ? `<span class="ll-arrow">→</span>` : `<span class="badge badge-navy">FRONT</span>`}
      <div class="queue-node-card">
        <div><strong>Request #${item.requestID}</strong> • Book ID #${item.bookID}</div>
        <div style="font-weight:600; color:#5B4636;">${esc(item.bookTitle)}</div>
        <div class="muted" style="font-size:0.74rem;">${esc(item.studentName)} ${item.studentID ? `(${esc(item.studentID)})` : ""}</div>
        ${showActions ? `
          <div class="queue-request-actions">
            <button class="btn btn-sage btn-sm" data-resolve-request="accept" data-request-id="${item.requestID}">Accept</button>
            <button class="btn btn-outline btn-sm" data-resolve-request="reject" data-request-id="${item.requestID}">Reject</button>
          </div>
        ` : ""}
      </div>
      ${idx === items.length - 1 ? `<span class="badge badge-yellow">REAR</span>` : ""}
    `).join("");
  }

  function renderStack(stackData) {
    const items = (stackData && stackData.items) || [];
    if (items.length === 0) {
      return `<div class="muted">Stack is empty (top == NULL).</div>`;
    }
    return items.map((item, idx) => `
      <div class="stack-frame ${idx === 0 ? "is-top" : ""}">
        <div style="display:flex; justify-content:space-between; align-items:center; gap:8px;">
          <span><strong>${idx === 0 ? "TOP → " : ""}${esc(item.type)}</strong></span>
          <span class="muted" style="font-size:0.74rem;">${esc(item.timestamp)}</span>
        </div>
        <div style="margin-top:3px;">${esc(item.description)}</div>
      </div>
    `).join("");
  }

  return {
    renderLinkedListChain,
    renderBstSvg,
    renderQueue,
    renderStack
  };
})();
