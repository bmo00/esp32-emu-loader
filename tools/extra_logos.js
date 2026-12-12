// Draws the logos of the extra emulators of docs/en/extra-emulators.md that publish none: names in
// letters of colours, made for this project. Writes
// docs/extra-emulators/logos/<folder>.png (transparent, to upload from the web page or to give to
// tools/make_logo.py) and out/assets/<folder>.img, the same logo as the web page makes it, for
// tools/preview.js.
//   node tools/extra_logos.js
const fs = require('fs');
const path = require('path');
const { chromium } = require('playwright');

const ROOT = path.join(__dirname, '..');
const DOCS = path.join(ROOT, 'docs', 'extra-emulators', 'logos');
const ASSETS = path.join(ROOT, 'out', 'assets');

// logos the emulators publish themselves: only for tools/preview.js, not copied to the docs (the
// page links to them)
const PUBLISHED = { especcy: 'https://raw.githubusercontent.com/SplinterGU/ESPeccy/master/logos/ESPeccy.png' };

// folder: lines of [text, colour] pieces, font size
const LOGOS = {
  coco: [
    [
      [
        ['Co', '#00ff00'],
        ['Co', '#ffffff'],
      ],
    ],
    112,
  ],
  appleii: [
    [
      [
        ['Apple ', '#ffffff'],
        [']', '#00ff00'],
        ['[', '#00ff00'],
      ],
    ],
    92,
  ],
  pcxt: [
    [
      [
        ['PC', '#55ffff'],
        ['/', '#ffffff'],
        ['XT', '#ff55ff'],
      ],
    ],
    104,
  ],
  macplus: [
    [
      [
        ['Mac', '#ffffff'],
        [' Plus', '#aaaaaa'],
      ],
    ],
    92,
  ],
  mc1000: [
    [
      [
        ['MC', '#ffff55'],
        ['-', '#ffffff'],
        ['1000', '#5555ff'],
      ],
    ],
    96,
  ],
};

function svg(lines, size) {
  const rows = lines
    .map(
      (parts, i) =>
        `<text x="224" y="${88 + i * size}" font-family="monospace" font-weight="900" font-size="${size}" text-anchor="middle">` +
        parts.map(([t, c]) => `<tspan fill="${c}">${t.replace(/&/g, '&amp;').replace(/</g, '&lt;')}</tspan>`).join('') +
        '</text>',
    )
    .join('');
  return `<svg xmlns="http://www.w3.org/2000/svg" width="448" height="128" viewBox="0 0 448 128">${rows}</svg>`;
}

// in the browser: the PNG of the logo, and the logo of the menu as the web page makes it (without
// the transparent margins, fitted in 92x28, 2 bits per colour and alpha)
async function render(src) {
  const img = new Image();
  img.src = src;
  await img.decode();
  const c = document.createElement('canvas');
  c.width = img.width;
  c.height = img.height;
  let g = c.getContext('2d');
  g.drawImage(img, 0, 0);
  const png = c.toDataURL('image/png');
  const all = g.getImageData(0, 0, c.width, c.height).data;
  let x0 = c.width,
    y0 = c.height,
    x1 = -1,
    y1 = -1;
  for (let y = 0; y < c.height; y++)
    for (let x = 0; x < c.width; x++)
      if (all[(y * c.width + x) * 4 + 3] > 100) {
        x0 = Math.min(x0, x);
        x1 = Math.max(x1, x);
        y0 = Math.min(y0, y);
        y1 = Math.max(y1, y);
      }
  const sw = x1 - x0 + 1,
    sh = y1 - y0 + 1,
    k = Math.min(92 / sw, 28 / sh);
  const w = Math.max(1, Math.round(sw * k)),
    h = Math.max(1, Math.round(sh * k));
  const t = document.createElement('canvas');
  t.width = w;
  t.height = h;
  g = t.getContext('2d');
  g.imageSmoothingQuality = 'high';
  g.drawImage(c, x0, y0, sw, sh, 0, 0, w, h);
  const d = g.getImageData(0, 0, w, h).data,
    px = [];
  for (let i = 0; i < d.length; i += 4) {
    const a = d[i + 3] / 255,
      q = v => Math.round((v * a) / 85);
    px.push(a < 0.4 ? 0 : q(d[i]) | (q(d[i + 1]) << 2) | (q(d[i + 2]) << 4) | 0xc0);
  }
  return { png, w, h, px };
}

(async () => {
  fs.mkdirSync(DOCS, { recursive: true });
  fs.mkdirSync(ASSETS, { recursive: true });
  const browser = await chromium.launch();
  const page = await browser.newPage();
  for (const [key, url] of Object.entries(PUBLISHED)) {
    const r = await fetch(url);
    if (!r.ok) throw new Error(`${url}: HTTP ${r.status}`);
    const src = 'data:image/png;base64,' + Buffer.from(await r.arrayBuffer()).toString('base64');
    const x = await page.evaluate(render, src);
    const head = Buffer.alloc(8);
    head.write('IMG1');
    head.writeUInt16LE(x.w, 4);
    head.writeUInt16LE(x.h, 6);
    fs.writeFileSync(path.join(ASSETS, `${key}.img`), Buffer.concat([head, Buffer.from(x.px)]));
    console.log(`${key}: ${x.w}x${x.h} (its own logo)`);
  }
  for (const [key, [lines, size]] of Object.entries(LOGOS)) {
    const src = 'data:image/svg+xml;base64,' + Buffer.from(svg(lines, size)).toString('base64');
    const r = await page.evaluate(render, src);
    fs.writeFileSync(path.join(DOCS, `${key}.png`), Buffer.from(r.png.split(',')[1], 'base64'));
    const head = Buffer.alloc(8);
    head.write('IMG1');
    head.writeUInt16LE(r.w, 4);
    head.writeUInt16LE(r.h, 6);
    fs.writeFileSync(path.join(ASSETS, `${key}.img`), Buffer.concat([head, Buffer.from(r.px)]));
    console.log(`${key}: ${r.w}x${r.h}`);
  }
  await browser.close();
})().catch(e => {
  console.error(e.message);
  process.exit(1);
});
