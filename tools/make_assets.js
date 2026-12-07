// Makes the artwork of the menu in the loader format. The logos of ESPectrum and CPCESP are
// downloaded from their sites (used with the permission of their author; they are not stored in this
// repository); the logo of the loader, the name of MSPX (as its site shows it) and the flags are
// drawn here.
//   npm install playwright && node tools/make_assets.js
// Output: main/generated/assets.inc, built into the firmware (not committed), and out/assets/*.img
// for tools/preview.js. Run it before idf.py build; without it the menu shows text instead.
const fs = require('fs');
const path = require('path');
const { chromium } = require('playwright');

const OUT = path.join(__dirname, '..', 'out', 'assets');
const INC = path.join(__dirname, '..', 'main', 'generated', 'assets.inc');

const ESPECTRUM_LOGO = 'https://zxespectrum.speccy.org/wp-content/uploads/2023/05/ESPectrum-logo-v02-2.png';
const CPCESP_LOGO = 'https://retroespmachine.com/images/CPCESP_logo.png';

async function get(url) {
  const r = await fetch(url);
  if (!r.ok) throw new Error(`${url}: HTTP ${r.status}`);
  return Buffer.from(await r.arrayBuffer());
}
const dataUrl = (buf, type) => `data:${type};base64,${buf.toString('base64')}`;
function svgUrl(svg, w, h) {
  const open = svg.slice(0, svg.indexOf('>') + 1);
  let tag = open.replace(/\s(width|height|style|class|xmlns)="[^"]*"/g, '');
  tag = tag.replace(
    '<svg',
    `<svg xmlns="http://www.w3.org/2000/svg" width="${w}" height="${h}" preserveAspectRatio="none"`,
  );
  return dataUrl(Buffer.from(tag + svg.slice(open.length)), 'image/svg+xml');
}

// Runs in the browser: scales an image to w*h and returns RGBA2222 bytes. vivid: more saturation
// and brightness first, so flag colours do not end up as dull ones of the 64 colour palette.
async function convert({ src, w, h, inset, vivid }) {
  const img = new Image();
  img.src = src;
  await img.decode();
  const c = document.createElement('canvas');
  c.width = w;
  c.height = h;
  const g = c.getContext('2d');
  g.imageSmoothingQuality = 'high';
  const dx = img.width * inset,
    dy = img.height * inset;
  g.drawImage(img, dx, dy, img.width - 2 * dx, img.height - 2 * dy, 0, 0, w, h);
  const d = g.getImageData(0, 0, w, h).data,
    out = [];
  if (vivid)
    for (let i = 0; i < d.length; i += 4) {
      const r = d[i],
        g = d[i + 1],
        b = d[i + 2],
        max = Math.max(r, g, b),
        min = Math.min(r, g, b);
      if (max === 0) continue;
      const s = Math.min(1, ((max - min) / max) * 1.4),
        v = Math.min(255, max * 1.25);
      // same hue, new saturation and value
      for (let k = 0; k < 3; k++) d[i + k] = v - ((max - d[i + k]) / (max - min || 1)) * s * v;
    }
  for (let i = 0; i < d.length; i += 4) {
    const a = d[i + 3] / 255,
      q = v => Math.round((v * a) / 85);
    out.push(a < 0.4 ? 0 : q(d[i]) | (q(d[i + 1]) << 2) | (q(d[i + 2]) << 4) | 0xc0);
  }
  return out;
}

// the logo of the loader: its name, and the four stripes of the screens
function logoSvg() {
  const stripes = ['#ff0000', '#ffff00', '#00ff00', '#00ffff']
    .map(
      (c, i) =>
        `<polygon points="${1170 + i * 26},116 ${1206 + i * 26},6 ${1226 + i * 26},6 ${1190 + i * 26},116" fill="${c}"/>`,
    )
    .join('');
  return (
    '<svg viewBox="0 0 1318 122"><rect width="1318" height="122" fill="#000"/>' +
    '<text x="596" y="96" font-family="monospace" font-weight="900" font-size="98" text-anchor="middle" letter-spacing="2">' +
    '<tspan fill="#fff">ESP32 </tspan><tspan fill="#00ffff">EMU </tspan><tspan fill="#ffaa00">LOADER</tspan></text>' +
    stripes +
    '</svg>'
  );
}

// a name in letters of colours, for the emulators drawn here
function nameSvg(parts, size = 26) {
  return (
    '<svg viewBox="0 0 112 32"><rect width="112" height="32" fill="#000"/>' +
    `<text x="56" y="24" font-family="monospace" font-weight="900" font-size="${size}" text-anchor="middle">` +
    parts.map(([t, c]) => `<tspan fill="${c}">${t}</tspan>`).join('') +
    '</text></svg>'
  );
}

// the flags of the languages, 3:2
const FLAGS = {
  en:
    '<svg viewBox="0 0 60 40"><rect width="60" height="40" fill="#012169"/>' +
    '<path d="M0,0 L60,40 M60,0 L0,40" stroke="#fff" stroke-width="8"/>' +
    '<path d="M0,0 L60,40 M60,0 L0,40" stroke="#c8102e" stroke-width="3"/>' +
    '<path d="M30,0 V40 M0,20 H60" stroke="#fff" stroke-width="12"/>' +
    '<path d="M30,0 V40 M0,20 H60" stroke="#c8102e" stroke-width="7"/></svg>',
  es: '<svg viewBox="0 0 60 40"><rect width="60" height="40" fill="#c60b1e"/><rect y="10" width="60" height="20" fill="#ffc400"/></svg>',
  pt:
    '<svg viewBox="0 0 60 40"><rect width="60" height="40" fill="#ff0000"/><rect width="24" height="40" fill="#006600"/>' +
    '<circle cx="24" cy="20" r="8" fill="#ffff00"/></svg>',
  it:
    '<svg viewBox="0 0 60 40"><rect width="20" height="40" fill="#009246"/><rect x="20" width="20" height="40" fill="#fff"/>' +
    '<rect x="40" width="20" height="40" fill="#ce2b37"/></svg>',
  fr:
    '<svg viewBox="0 0 60 40"><rect width="20" height="40" fill="#0055a4"/><rect x="20" width="20" height="40" fill="#fff"/>' +
    '<rect x="40" width="20" height="40" fill="#ef4135"/></svg>',
};

(async () => {
  const jobs = [
    ['logo', svgUrl(logoSvg(), 1318, 122), 304, 28, 0],
    ['espectrum', dataUrl(await get(ESPECTRUM_LOGO), 'image/png'), 92, 27, 0],
    ['cpcesp', dataUrl(await get(CPCESP_LOGO), 'image/png'), 92, 26, 0.01],
    [
      'mspx',
      svgUrl(
        nameSvg([
          ['M', '#fff'],
          ['SP', '#e7352c'],
          ['X', '#fff'],
        ]),
        448,
        128,
      ),
      92,
      28,
      0,
    ],
  ];
  for (const lang of ['en', 'es', 'pt', 'it', 'fr'])
    jobs.push([`flag_${lang}`, svgUrl(FLAGS[lang], 210, 140), 21, 14, 0, true]); // inside an options row
  fs.mkdirSync(OUT, { recursive: true });
  fs.mkdirSync(path.dirname(INC), { recursive: true });
  const arrays = [],
    table = [];
  const browser = await chromium.launch();
  const page = await browser.newPage();
  for (const [name, src, w, h, inset, vivid] of jobs) {
    const head = Buffer.alloc(8);
    head.write('IMG1');
    head.writeUInt16LE(w, 4);
    head.writeUInt16LE(h, 6);
    const pixels = await page.evaluate(convert, { src, w, h, inset, vivid: !!vivid });
    const file = Buffer.concat([head, Buffer.from(pixels)]);
    fs.writeFileSync(path.join(OUT, `${name}.img`), file);
    // in the firmware: "IMG2", width, height, then (count, value) pairs
    const rle = [];
    for (let i = 0; i < pixels.length;) {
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
  fs.writeFileSync(
    INC,
    '// Generated by tools/make_assets.js. Do not commit.\n' +
      arrays.join('\n') +
      '\nstatic const Asset ASSETS[] = {\n' +
      table.join('\n') +
      '\n};\n',
  );
  console.log(`${path.relative(process.cwd(), INC)} written`);
  await browser.close();
})().catch(e => {
  console.error(e.message);
  process.exit(1);
});
