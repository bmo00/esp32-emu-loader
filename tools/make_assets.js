// Downloads the artwork from the official sites and converts it to the loader format.
// The images are not stored in this repository: they belong to their authors.
//   npm install playwright && node tools/make_assets.js
// Output: main/generated/assets.inc, built into the firmware (not committed), and out/assets/*.img
// for tools/preview.js. Run it before idf.py build; without it the menu shows text instead.
const fs = require('fs');
const path = require('path');
const { chromium } = require('playwright');

const SITE = 'https://retroespmachine.com/';
const ESPECTRUM_LOGO = 'https://zxespectrum.speccy.org/wp-content/uploads/2023/05/ESPectrum-logo-v02-2.png';
const CPCESP_LOGO = SITE + 'images/CPCESP_logo.png';
const OUT = path.join(__dirname, '..', 'out', 'assets');
const INC = path.join(__dirname, '..', 'main', 'generated', 'assets.inc');

async function get(url) {
  const r = await fetch(url);
  if (!r.ok) throw new Error(`${url}: HTTP ${r.status}`);
  return Buffer.from(await r.arrayBuffer());
}
const dataUrl = (buf, type) => `data:${type};base64,${buf.toString('base64')}`;
function svgUrl(svg, w, h) {
  const open = svg.slice(0, svg.indexOf('>') + 1);
  let tag = open.replace(/\s(width|height|style|class|xmlns)="[^"]*"/g, '');
  tag = tag.replace('<svg', `<svg xmlns="http://www.w3.org/2000/svg" width="${w}" height="${h}" preserveAspectRatio="none"`);
  return dataUrl(Buffer.from(tag + svg.slice(open.length)), 'image/svg+xml');
}

// Runs in the browser: scales an image to w*h and returns RGBA2222 bytes. vivid: more saturation
// and brightness first, so flag colours do not end up as dull ones of the 64 colour palette.
async function convert({ src, w, h, inset, vivid }) {
  const img = new Image();
  img.src = src;
  await img.decode();
  const c = document.createElement('canvas');
  c.width = w; c.height = h;
  const g = c.getContext('2d');
  g.imageSmoothingQuality = 'high';
  const dx = img.width * inset, dy = img.height * inset;
  g.drawImage(img, dx, dy, img.width - 2 * dx, img.height - 2 * dy, 0, 0, w, h);
  const d = g.getImageData(0, 0, w, h).data, out = [];
  if (vivid) for (let i = 0; i < d.length; i += 4) {
    const r = d[i], g = d[i + 1], b = d[i + 2], max = Math.max(r, g, b), min = Math.min(r, g, b);
    if (max === 0) continue;
    const s = Math.min(1, (max - min) / max * 1.4), v = Math.min(255, max * 1.25);
    // same hue, new saturation and value
    for (let k = 0; k < 3; k++) d[i + k] = v - (max - d[i + k]) / (max - min || 1) * s * v;
  }
  for (let i = 0; i < d.length; i += 4) {
    const a = d[i + 3] / 255, q = v => Math.round(v * a / 85);
    out.push(a < 0.4 ? 0 : q(d[i]) | q(d[i + 1]) << 2 | q(d[i + 2]) << 4 | 0xC0);
  }
  return out;
}

// MSPX has no logo file: drawn with the colours of its card on the site
function mspxSvg() {
  return '<svg viewBox="0 0 112 32"><rect width="112" height="32" fill="#000"/>' +
    '<text x="56" y="25" font-family="monospace" font-weight="900" font-size="28" text-anchor="middle">' +
    '<tspan fill="#fff">M</tspan><tspan fill="#e7352c">SP</tspan><tspan fill="#fff">X</tspan></text></svg>';
}

(async () => {
  const html = (await get(SITE)).toString();
  const logo = (html.match(/<svg[^>]*viewBox="0 0 659[\s\S]*?<\/svg>/) || [])[0];
  if (!logo) throw new Error('site logo not found');
  const jobs = [
    ['logo', svgUrl(logo, 1318, 122), 304, 28, 0],
    ['espectrum', dataUrl(await get(ESPECTRUM_LOGO), 'image/png'), 92, 27, 0],
    ['cpcesp', dataUrl(await get(CPCESP_LOGO), 'image/png'), 92, 26, 0.01],
    ['mspx', svgUrl(mspxSvg(), 448, 128), 92, 28, 0],
  ];
  for (const lang of ['en', 'es', 'pt', 'it', 'fr']) {
    const m = html.match(new RegExp(`<template id="flag-${lang}"[^>]*>\\s*(<svg[\\s\\S]*?</svg>)\\s*</template>`));
    if (!m) throw new Error(`flag ${lang} not found`);
    // the site paints the blue of the Union Jack with CSS: added here
    let svg = m[1];
    if (lang === 'en' && !/#012169/i.test(svg)) svg = svg.replace(/(<svg[^>]*>)/, '$1<rect width="60" height="30" fill="#012169"/>');
    jobs.push([`flag_${lang}`, svgUrl(svg, 210, 140), 21, 14, 0, true]);  // inside an options row (15 pixels)
  }
  fs.mkdirSync(OUT, { recursive: true });
  fs.mkdirSync(path.dirname(INC), { recursive: true });
  const arrays = [], table = [];
  const browser = await chromium.launch();
  const page = await browser.newPage();
  for (const [name, src, w, h, inset, vivid] of jobs) {
    const head = Buffer.alloc(8);
    head.write('IMG1'); head.writeUInt16LE(w, 4); head.writeUInt16LE(h, 6);
    const pixels = await page.evaluate(convert, { src, w, h, inset, vivid: !!vivid });
    const file = Buffer.concat([head, Buffer.from(pixels)]);
    fs.writeFileSync(path.join(OUT, `${name}.img`), file);
    // in the firmware: "IMG2", width, height, then (count, value) pairs
    const rle = [];
    for (let i = 0; i < pixels.length; ) {
      let n = 1;
      while (i + n < pixels.length && n < 255 && pixels[i + n] === pixels[i]) n++;
      rle.push(n, pixels[i]);
      i += n;
    }
    const packed = Buffer.concat([Buffer.from('IMG2'), head.subarray(4), Buffer.from(rle)]);
    const bytes = [...packed].join(',').replace(/((?:\d+,){32})/g, '$1\n  ');
    arrays.push(`static const uint8_t ASSET_${name}[] = {\n  ${bytes}\n};`);
    table.push(`  { "${name}", ASSET_${name}, sizeof(ASSET_${name}) },`);
    console.log(`${name}.img ${w}x${h}, ${w * h} -> ${packed.length} bytes`);
  }
  fs.writeFileSync(INC, '// Generated by tools/make_assets.js from the official sites. Do not commit.\n' +
    arrays.join('\n') + '\nstatic const Asset ASSETS[] = {\n' + table.join('\n') + '\n};\n');
  console.log(`${path.relative(process.cwd(), INC)} written`);
  await browser.close();
})().catch(e => { console.error(e.message); process.exit(1); });
