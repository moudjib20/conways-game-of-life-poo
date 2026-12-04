// node render.js page.html out.png
const { chromium } = require('playwright');
(async () => {
  const [page_, out] = process.argv.slice(2);
  const b = await chromium.launch();
  const p = await b.newPage({ viewport: { width: 3000, height: 3000 }, deviceScaleFactor: 2 });
  p.on('pageerror', e => console.error('PAGE ERROR', e.message));
  p.on('console', m => console.log('console:', m.text()));
  await p.goto('file://' + require('path').resolve(page_));
  await p.waitForFunction(() => window.__size);
  const s = await p.evaluate(() => window.__size);
  await p.screenshot({ path: out, clip: { x: 0, y: 0, width: s.w, height: s.h } });
  console.log(out, s);
  await b.close();
})();
