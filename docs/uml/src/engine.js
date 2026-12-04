// Small UML drawing engine: HTML boxes + SVG connectors, rendered by Chromium.
const NS = 'http://www.w3.org/2000/svg';
const canvas = document.getElementById('canvas');
const svg = document.createElementNS(NS, 'svg');
svg.setAttribute('id', 'links');
canvas.appendChild(svg);
svg.innerHTML = `
<defs>
 <marker id="tri" viewBox="0 0 20 20" refX="19" refY="10" markerWidth="18" markerHeight="18" orient="auto-start-reverse" markerUnits="userSpaceOnUse">
   <path d="M1,1 L19,10 L1,19 Z" fill="#fff" stroke="#222" stroke-width="1.4"/></marker>
 <marker id="open" viewBox="0 0 20 20" refX="18" refY="10" markerWidth="14" markerHeight="14" orient="auto-start-reverse" markerUnits="userSpaceOnUse">
   <path d="M2,2 L18,10 L2,18" fill="none" stroke="#222" stroke-width="1.6"/></marker>
 <marker id="filled" viewBox="0 0 20 20" refX="18" refY="10" markerWidth="12" markerHeight="12" orient="auto-start-reverse" markerUnits="userSpaceOnUse">
   <path d="M1,2 L19,10 L1,18 Z" fill="#222"/></marker>
 <marker id="diamondF" viewBox="0 0 24 14" refX="23" refY="7" markerWidth="24" markerHeight="14" orient="auto-start-reverse" markerUnits="userSpaceOnUse">
   <path d="M1,7 L12,1 L23,7 L12,13 Z" fill="#222" stroke="#222"/></marker>
 <marker id="diamondH" viewBox="0 0 24 14" refX="23" refY="7" markerWidth="24" markerHeight="14" orient="auto-start-reverse" markerUnits="userSpaceOnUse">
   <path d="M1,7 L12,1 L23,7 L12,13 Z" fill="#fff" stroke="#222" stroke-width="1.3"/></marker>
</defs>`;

function el(tag, cls, html) { const e = document.createElement(tag); if (cls) e.className = cls; if (html !== undefined) e.innerHTML = html; return e; }
function place(e, x, y) { e.style.left = x + 'px'; e.style.top = y + 'px'; canvas.appendChild(e); return e; }
const nodes = {};

// ---------- class boxes ----------
// spec: {id, x, y, name, stereo, abstract, attrs:[...], ops:[...], w}
// member text: prefix '$' = static (underlined), '*' = abstract (italic)
function member(t) {
  let cls = 'm';
  if (t.startsWith('$')) { cls += ' st'; t = t.slice(1); }
  if (t.startsWith('*')) { cls += ' ab'; t = t.slice(1); }
  return `<div class="${cls}">${t.replace(/</g, '&lt;').replace(/>/g, '&gt;').replace(/&lt;&lt;/g,'«').replace(/&gt;&gt;/g,'»')}</div>`;
}
function cls(s) {
  const d = el('div', 'class' + (s.small ? ' small' : ''));
  let head = '';
  if (s.stereo) head += `<div class="stereo">«${s.stereo}»</div>`;
  head += `<div class="cname${s.abstract ? ' ab' : ''}">${s.name}</div>`;
  d.appendChild(el('div', 'chead', head));
  if (s.attrs !== null) d.appendChild(el('div', 'comp', (s.attrs || []).map(member).join('')));
  if (s.ops !== null) d.appendChild(el('div', 'comp', (s.ops || []).map(member).join('')));
  if (s.w) d.style.width = s.w + 'px';
  nodes[s.id] = place(d, s.x, s.y);
  return d;
}
function pkg(s) { // {id,x,y,w,h,name}
  const d = el('div', 'pkg');
  d.style.width = s.w + 'px'; d.style.height = s.h + 'px';
  const tab = el('div', 'pkgtab', s.name);
  d.appendChild(tab);
  if (s.note) d.appendChild(el('div', 'pkgnote', s.note));
  if (s.color) d.style.background = s.color;
  nodes[s.id] = place(d, s.x, s.y);
  return d;
}
function box(s) { // generic node: {id,x,y,cls,html,w,h}
  const d = el('div', s.cls || 'action', s.html || '');
  if (s.w) d.style.width = s.w + 'px';
  if (s.h) d.style.height = s.h + 'px';
  nodes[s.id] = place(d, s.x, s.y);
  return d;
}
function text(s) { const d = el('div', s.cls || 'free', s.html); if (s.w) d.style.width = s.w + 'px'; return place(d, s.x, s.y); }

// ---------- connectors ----------
function rect(id) {
  const n = nodes[id]; const c = canvas.getBoundingClientRect(); const r = n.getBoundingClientRect();
  return { x: r.left - c.left, y: r.top - c.top, w: r.width, h: r.height };
}
function anchor(id, side, f) {
  const r = rect(id); f = (f === undefined) ? 0.5 : f;
  if (side === 'top') return [r.x + r.w * f, r.y];
  if (side === 'bottom') return [r.x + r.w * f, r.y + r.h];
  if (side === 'left') return [r.x, r.y + r.h * f];
  if (side === 'right') return [r.x + r.w, r.y + r.h * f];
  if (side === 'center') return [r.x + r.w / 2, r.y + r.h / 2];
}
function addText(x, y, t, anchorPos, cls2) {
  const tx = document.createElementNS(NS, 'text');
  tx.setAttribute('x', x); tx.setAttribute('y', y);
  tx.setAttribute('text-anchor', anchorPos || 'middle');
  tx.setAttribute('class', cls2 || 'lbl');
  const lines = String(t).split('\n');
  lines.forEach((l, i) => { const ts = document.createElementNS(NS, 'tspan'); ts.setAttribute('x', x); ts.setAttribute('dy', i === 0 ? 0 : '1.15em'); ts.textContent = l; tx.appendChild(ts); });
  svg.appendChild(tx);
  // white background for readability
  const b = tx.getBBox();
  const bg = document.createElementNS(NS, 'rect');
  bg.setAttribute('x', b.x - 2); bg.setAttribute('y', b.y - 1); bg.setAttribute('width', b.width + 4); bg.setAttribute('height', b.height + 2);
  bg.setAttribute('fill', 'white'); bg.setAttribute('opacity', cls2 === 'guard' || cls2 === 'lbl' ? 0.92 : 0);
  svg.insertBefore(bg, tx);
  return tx;
}
// e: {from, fs, ff, to, ts, tf, route:'straight'|'hv'|'vh'|'vhv'|'hvh', mid, pts:[[x,y]..], dash, start, end, label, lpos:[dx,dy], seg, sl, el, slp, elp}
function link(e) {
  const p1 = e.p1 || anchor(e.from, e.fs, e.ff);
  const p2 = e.p2 || anchor(e.to, e.ts, e.tf);
  let pts = [p1];
  const r = e.route || 'straight';
  if (e.pts) pts = pts.concat(e.pts);
  else if (r === 'hv') pts.push([p2[0], p1[1]]);
  else if (r === 'vh') pts.push([p1[0], p2[1]]);
  else if (r === 'vhv') { const m = e.mid !== undefined ? e.mid : (p1[1] + p2[1]) / 2; pts.push([p1[0], m], [p2[0], m]); }
  else if (r === 'hvh') { const m = e.mid !== undefined ? e.mid : (p1[0] + p2[0]) / 2; pts.push([m, p1[1]], [m, p2[1]]); }
  pts.push(p2);
  const pl = document.createElementNS(NS, 'polyline');
  pl.setAttribute('points', pts.map(p => p.join(',')).join(' '));
  pl.setAttribute('fill', 'none'); pl.setAttribute('stroke', '#222'); pl.setAttribute('stroke-width', e.sw || 1.4);
  if (e.dash) pl.setAttribute('stroke-dasharray', '7,5');
  if (e.start) pl.setAttribute('marker-start', `url(#${e.start})`);
  if (e.end) pl.setAttribute('marker-end', `url(#${e.end})`);
  svg.appendChild(pl);
  if (e.label) {
    const s = e.seg !== undefined ? e.seg : Math.floor((pts.length - 1) / 2);
    const a = pts[s], b = pts[s + 1];
    const d = e.lpos || [0, -6];
    addText((a[0] + b[0]) / 2 + d[0], (a[1] + b[1]) / 2 + d[1], e.label, e.lanchor || 'middle', e.lcls || 'lbl');
  }
  if (e.sl) { const d = e.slp || [10, -6]; addText(p1[0] + d[0], p1[1] + d[1], e.sl, 'middle', 'mult'); }
  if (e.el) { const d = e.elp || [10, -6]; addText(p2[0] + d[0], p2[1] + d[1], e.el, 'middle', 'mult'); }
  return pts;
}
function fit() {
  let maxX = 0, maxY = 0;
  canvas.querySelectorAll('.class,.pkg,.action,.free,.dec,.ini,.fin,.lane,.bar,.note,.obj,.frag').forEach(n => {
    const r = n.getBoundingClientRect(); maxX = Math.max(maxX, r.right); maxY = Math.max(maxY, r.bottom);
  });
  svg.querySelectorAll('polyline,text,rect,line').forEach(n => { const b = n.getBoundingClientRect(); maxX = Math.max(maxX, b.right); maxY = Math.max(maxY, b.bottom); });
  window.__size = { w: Math.ceil(maxX + 20), h: Math.ceil(maxY + 20) };
}
