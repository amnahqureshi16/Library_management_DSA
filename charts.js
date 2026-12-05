/**
 * Pure SVG Charts for Library Statistics
 */
const LibraryCharts = (() => {
  const esc = (s) => VisualShelf.escHtml(s);

  function renderRackStackedBarChart(racks) {
    if (!racks || !racks.length) return "";
    const rowH = 34;
    const width = 620;
    const height = racks.length * rowH + 36;
    const labelW = 175;
    const barMaxW = 365;

    let svg = `<svg viewBox="0 0 ${width} ${height}" width="100%" xmlns="http://www.w3.org/2000/svg">`;
    racks.forEach((r, idx) => {
      const y = 14 + idx * rowH;
      const cap = Math.max(1, r.totalCapacity);
      const occW = Math.round((r.occupiedSpaces / cap) * barMaxW);
      const remW = Math.max(0, barMaxW - occW);

      svg += `
        <text x="4" y="${y + 16}" font-size="12" font-weight="600" fill="#5B4636">${esc(r.rackCode)} (${esc(r.subject.split(" ")[0])})</text>
        <rect x="${labelW}" y="${y + 3}" width="${occW}" height="18" rx="4" fill="#536848" />
        <rect x="${labelW + occW}" y="${y + 3}" width="${remW}" height="18" rx="4" fill="#FBF3D9" stroke="#C9A95E" stroke-width="0.8" />
        <text x="${labelW + barMaxW + 10}" y="${y + 16}" font-size="11.5" font-weight="700" fill="#5B4636">${r.occupiedSpaces}/${r.totalCapacity} (${r.occupancyPercent}%)</text>
      `;
    });
    svg += "</svg>";
    return svg;
  }

  function renderAvailabilityDonut(stats) {
    const totalCap = Math.max(1, stats.totalCapacity || 500);
    const availBooks = stats.availableBooks || 0;
    const issuedBooks = stats.issuedBooks || 0;
    const emptySpaces = stats.remainingSpaces || 0;

    const r = 68;
    const c = 2 * Math.PI * r;
    const pAvail = (availBooks / totalCap) * c;
    const pIssued = (issuedBooks / totalCap) * c;
    const pEmpty = (emptySpaces / totalCap) * c;

    return `
      <div style="display:flex; align-items:center; gap:24px; flex-wrap:wrap;">
        <svg width="190" height="190" viewBox="0 0 190 190">
          <g transform="rotate(-90 95 95)">
            <circle cx="95" cy="95" r="${r}" fill="none" stroke="#FBF3D9" stroke-width="26"
                    stroke-dasharray="${pEmpty} ${c}" stroke-dashoffset="0" />
            <circle cx="95" cy="95" r="${r}" fill="none" stroke="#536848" stroke-width="26"
                    stroke-dasharray="${pAvail} ${c}" stroke-dashoffset="${-pEmpty}" />
            <circle cx="95" cy="95" r="${r}" fill="none" stroke="#A64B45" stroke-width="26"
                    stroke-dasharray="${pIssued} ${c}" stroke-dashoffset="${-(pEmpty + pAvail)}" />
          </g>
          <text x="95" y="90" text-anchor="middle" font-size="22" font-weight="700" fill="#5B4636">${stats.occupancyPercent}%</text>
          <text x="95" y="109" text-anchor="middle" font-size="11" fill="#78685B">Occupied</text>
        </svg>
        <div style="display:flex; flex-direction:column; gap:9px; font-size:0.88rem;">
          <div><i class="swatch-green"></i> <strong>Available Books:</strong> ${availBooks}</div>
          <div><i class="swatch-issued"></i> <strong>Issued Books:</strong> ${issuedBooks}</div>
          <div><i class="swatch-yellow"></i> <strong>Empty Shelf Spaces:</strong> ${emptySpaces}</div>
          <div style="padding-top:4px; border-top:1px solid #E9DED2;"><strong>Total Library Capacity:</strong> ${totalCap} slots</div>
        </div>
      </div>
    `;
  }

  function renderShelfHeatmap(racks) {
    if (!racks || !racks.length) return "";
    const shelves = racks[0].shelves || [];
    let html = `<table class="heatmap-table"><thead><tr><th>Subject Rack</th>`;
    for (const s of shelves) {
      html += `<th>${esc(s.shelfNumber)}</th>`;
    }
    html += `<th>Total</th></tr></thead><tbody>`;

    for (const r of racks) {
      html += `<tr><td>${esc(r.rackCode)} – ${esc(r.subject)}</td>`;
      for (const s of r.shelves || []) {
        const ratio = s.capacity > 0 ? s.occupied / s.capacity : 0;
        let bg = "#FBF3D9";
        let color = "#66501F";
        if (ratio >= 0.8) { bg = "#536848"; color = "#FFFFFF"; }
        else if (ratio >= 0.4) { bg = "#D5E0CC"; color = "#40523A"; }
        else if (ratio > 0) { bg = "#E7EEE3"; color = "#40523A"; }
        html += `<td style="background:${bg}; color:${color}; font-weight:700;">${s.occupied}/${s.capacity}</td>`;
      }
      html += `<td><strong>${r.occupiedSpaces}/${r.totalCapacity}</strong></td></tr>`;
    }

    html += `</tbody></table>`;
    return html;
  }

  return {
    renderRackStackedBarChart,
    renderAvailabilityDonut,
    renderShelfHeatmap
  };
})();
