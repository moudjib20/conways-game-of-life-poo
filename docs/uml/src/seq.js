// Sequence diagram engine (uses engine.js helpers: el, place, addText, svg, NS)
function seq(parts, steps, opt) {
  opt = opt || {};
  const top = opt.top || 20, dy = opt.dy || 34;
  const P = {};
  // heads
  parts.forEach(p => {
    const d = p.actor ? el('div', 'actor', `<svg width="30" height="44" style="display:block;margin:0 auto"><circle cx="15" cy="8" r="7" fill="none" stroke="#222" stroke-width="1.5"/><path d="M15,15 V30 M3,21 H27 M15,30 L5,43 M15,30 L25,43" stroke="#222" stroke-width="1.5" fill="none"/></svg>${p.label}`)
                      : el('div', 'obj', p.label);
    place(d, 0, 0);
    const w = d.getBoundingClientRect().width;
    P[p.id] = { x: p.x, el: d, w: w, created: !!p.created, stack: [], top: top };
    if (!p.created) { d.style.left = (p.x - w / 2) + 'px'; d.style.top = top + 'px'; }
    else d.style.visibility = 'hidden';
  });
  const headH = Math.max(...parts.filter(p => !p.created).map(p => P[p.id].el.getBoundingClientRect().height));
  parts.forEach(p => { if (!p.created) P[p.id].lineTop = top + P[p.id].el.getBoundingClientRect().height; });
  let y = top + headH + 24;
  const bars = []; const frags = [];
  const barX = (id, lvl) => P[id].x - 6 + 6 * lvl;
  function edge(id, towardsX) { // x of the active bar edge facing towardsX
    const s = P[id].stack.length; if (s === 0) return P[id].x;
    const bx = barX(id, s - 1); return towardsX > P[id].x ? bx + 12 : bx;
  }
  function push(id, yy) { P[id].stack.push(yy); }
  function pop(id, yy) { const st = P[id].stack.pop(); if (st === undefined) return; bars.push([id, P[id].stack.length, st, yy]); }
  function arrow(x1, x2, yy, label, dashed, head) {
    link({ p1: [x1, yy], p2: [x2, yy], dash: dashed, end: head, label: label, lpos: [0, -6], sw: 1.3 });
  }
  (opt.initial || []).forEach(id => push(id, y - 14));
  for (const s of steps) {
    if (s.t === 'call' || s.t === 'async') {
      if (s.from === s.to) {
        const x1 = edge(s.from, 1e9);
        const lvl = P[s.from].stack.length;
        const x2 = barX(s.from, lvl) + 12;
        link({ p1: [x1, y], p2: [x2, y + 16], pts: [[x1 + 32, y], [x1 + 32, y + 16]], end: 'filled', sw: 1.3 });
        addText(x1 + 38, y - 4, s.label, 'start', 'lbl');
        push(s.from, y + 10); y += 22;
        if (s.ret !== false && s.simple) { y += 6; pop(s.from, y); }
      } else {
        const tx = P[s.to].x; const fx = edge(s.from, tx);
        const lvl = P[s.to].stack.length; const bx = barX(s.to, lvl);
        const x2 = tx > P[s.from].x ? bx : bx + 12;
        arrow(fx, x2, y, s.label, false, s.t === 'async' ? 'open' : 'filled');
        if (s.t === 'call') push(s.to, y);
        if (s.r !== undefined) { // immediate return
          y += dy * 0.75; pop(s.to, y);
          if (s.r !== null) arrow(x2 + (tx > P[s.from].x ? 12 : -12), edge(s.from, tx), y, s.r, true, 'open');
        }
      }
      y += dy;
    } else if (s.t === 'ret') {
      const tx = P[s.to].x; const fx = edge(s.from, tx);
      pop(s.from, y);
      arrow(fx, edge(s.to, P[s.from].x), y, s.label, true, 'open'); y += dy;
    } else if (s.t === 'msg') { // dashed message without changing activations (exceptions, output)
      const tx = P[s.to].x; arrow(edge(s.from, tx), edge(s.to, P[s.from].x), y, s.label, !!s.dash, s.head || 'open'); y += dy;
    } else if (s.t === 'pop') { pop(s.p, y); y += s.gap || 8; }
    else if (s.t === 'push') { push(s.p, y); }
    else if (s.t === 'create') {
      const p = P[s.to]; const d = p.el; const h = d.getBoundingClientRect().height;
      d.style.visibility = 'visible'; d.style.left = (p.x - p.w / 2) + 'px'; d.style.top = (y - h / 2) + 'px';
      const fx = edge(s.from, p.x);
      const x2 = p.x > P[s.from].x ? p.x - p.w / 2 : p.x + p.w / 2;
      arrow(fx, x2, y, s.label, true, 'open');
      p.lineTop = y + h / 2;
      y += h / 2 + 12;
      if (s.act) { push(s.to, y - 6); }
      y += dy * 0.6;
    } else if (s.t === 'frag') { const depth = frags.filter(f => f.y1 === undefined).length; frags.push({ kind: s.kind, guard: s.guard, y0: y - 6, l: s.l, r: s.r, elses: [], depth: depth }); y += 52; }
    else if (s.t === 'else') { const f = frags.filter(f => f.y1 === undefined).pop(); f.elses.push([y - 4, s.guard]); y += 34; }
    else if (s.t === 'end') { const f = frags.filter(f => f.y1 === undefined).pop(); f.y1 = y - 8; y += 18; }
    else if (s.t === 'note') {
      const d = el('div', 'note', s.text); if (s.w) d.style.width = s.w + 'px';
      place(d, P[s.on].x + (s.dx || 20), y - 10);
      y += d.getBoundingClientRect().height + 8;
    } else if (s.t === 'gap') y += s.h;
  }
  y += 10;
  // close remaining activations
  Object.keys(P).forEach(id => { while (P[id].stack.length) pop(id, y); });
  // lifelines
  Object.keys(P).forEach(id => {
    const l = document.createElementNS(NS, 'line');
    l.setAttribute('x1', P[id].x); l.setAttribute('x2', P[id].x); l.setAttribute('y1', P[id].lineTop); l.setAttribute('y2', y + 16);
    l.setAttribute('stroke', '#555'); l.setAttribute('stroke-dasharray', '6,5'); l.setAttribute('stroke-width', 1.2);
    svg.insertBefore(l, svg.firstChild.nextSibling);
  });
  // activation bars
  bars.forEach(([id, lvl, a, b]) => {
    const r = document.createElementNS(NS, 'rect');
    r.setAttribute('x', barX(id, lvl)); r.setAttribute('y', a); r.setAttribute('width', 12); r.setAttribute('height', Math.max(8, b - a));
    r.setAttribute('fill', lvl ? '#e8eef8' : '#fff'); r.setAttribute('stroke', '#222'); r.setAttribute('stroke-width', 1.2);
    svg.insertBefore(r, svg.querySelector('polyline'));
  });
  // fragments
  frags.forEach(f => {
    const x0 = P[f.l].x - 70 + f.depth * 12, x1 = P[f.r].x + 70 - f.depth * 12;
    const d = el('div', 'frag'); d.style.width = (x1 - x0) + 'px'; d.style.height = (f.y1 - f.y0) + 'px';
    d.appendChild(el('div', 'fragtab', f.kind));
    const g = el('div', 'fragguard', f.guard ? '[' + f.guard + ']' : ''); g.style.left = '84px'; g.style.top = '22px'; d.appendChild(g);
    f.elses.forEach(([yy, gd]) => {
      const ln = el('div'); ln.style.cssText = `position:absolute;left:0;right:0;top:${yy - f.y0}px;border-top:1.4px dashed #333`; d.appendChild(ln);
      const g2 = el('div', 'fragguard', '[' + gd + ']'); g2.style.left = '84px'; g2.style.top = (yy - f.y0 + 4) + 'px'; d.appendChild(g2);
    });
    place(d, x0, f.y0);
  });
  fit();
}
