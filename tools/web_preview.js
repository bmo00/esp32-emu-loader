// Serves main/net/page.html with a simulated API (same answers as main/net/web.cpp), drives it in a
// browser (tabs, files with what each one is, uploads recognised before sending, the dialogs of the
// page, zip entries, versions on GitHub, loader updates, settings, screenshots) and saves
// out/preview/web-<lang>.png, web-zip-<lang>.png, web-sd-<lang>.png, web-versions-<lang>.png, web-loader-<lang>.png
// and web-phone-<lang>.png. It checks the page, not the board: the API of the board is tested on
// the hardware.
// Usage: node tools/web_preview.js [en|es|pt|it|fr]
const fs = require('fs');
const http = require('http');
const os = require('os');
const path = require('path');
const zlib = require('zlib');
const crypto = require('crypto');
const { chromium } = require('playwright');
const ROOT = path.join(__dirname, '..');
const page = fs.readFileSync(path.join(ROOT, 'main/net/page.html'));
let lang = process.argv[2] || 'en';
const EMU = ['espectrum', 'cpcesp', 'mspx'];
// path -> [size, time, what the menu knows of it]
const files = new Map([
  [
    'espectrum/Stable/ESPectrum.1.4.11.bin',
    [1572864, 1735000000, { v: '1.4.11', stage: 4, check: 3, origin: 1, loaded: true }],
  ],
  ['espectrum/Betas/ESPectrum.1.5.rc6.bin', [1616000, 1764000000, { v: '1.5.rc6', stage: 3, check: 3, origin: 4 }]],
  [
    'espectrum/Beta/firmware-1.5pr2-1.5pr3.upg',
    [1290000, 1760000000, { v: '1.5.pr3', stage: 2, check: 3, origin: 4, upg: true }],
  ],
  ['cpcesp/CPCESP-1.0.zip', [812000, 1763000000, {}]],
  ['cpcesp/all.zip', [5400000, 1764800000, {}]],
  ['mspx/MSPX.0.27.683.1.alpha.bin', [1426000, 1762000000, { v: '0.27.683.1.alpha', stage: 0, check: 0, origin: 0 }]],
]);
const valid = p => {
  const a = p.split('/');
  return EMU.includes(a[0]) && a.length >= 2 && a.length <= 5 && a.slice(1).every(x => x && !x.startsWith('.'));
};
// contents of the zip entries the page can download: compressed here, decompressed by the page
const entryData = name => Buffer.from(name.repeat(4000));
const zips = new Map([
  ['cpcesp/CPCESP-1.0.zip', [['CPCESP-1.0.bin', 1822384, true, { v: '1.0', stage: 4, check: 3, origin: 3 }]]],
  [
    'cpcesp/all.zip',
    [
      ['Prereleases/CPCESP.0.90.pr4.bin', 934896, true, { v: '0.90.pr4', stage: 2, check: 3, origin: 2 }],
      ['Prereleases/CPCESP.0.90.pr5.bin', 988192, true, { v: '0.90.pr5', stage: 2, check: 2, origin: 4 }],
      ['readme.txt', 1200, true, {}],
    ],
  ],
]);
// the version of version.txt runs on the board; the next minor one is "new" on GitHub
const CUR = (process.env.PREVIEW_VERSION || fs.readFileSync(path.join(ROOT, 'version.txt'), 'utf8').trim()).replace(
  /-.*/,
  '',
);
const NEXT = CUR.replace(/^(\d+)\.(\d+)\..*/, (m, a, b) => `${a}.${Number(b) + 1}.0`);
// versions on GitHub, as /api/github/scan answers
const offers = [
  {
    target: 'loader',
    repo: 'bmo00/emu-loader-esp32',
    tag: `v${NEXT}`,
    version: `${NEXT}`,
    asset: `loader-${NEXT}.bin`,
    size: 369248,
    date: '2026-12-20',
    prerelease: false,
    sha256: true,
    state: 'new',
  },
  {
    target: 'espectrum',
    repo: 'EremusOne/ESPectrum',
    tag: 'v1.4.15',
    version: '1.4.15',
    asset: 'ESPectrum.1.4.15.bin',
    size: 1655840,
    date: '2026-03-01',
    prerelease: false,
    sha256: true,
    state: 'new',
  },
  {
    target: 'espectrum',
    repo: 'EremusOne/ESPectrum',
    tag: 'v1.4.11',
    version: '1.4.11',
    asset: 'ESPectrum.1.4.11.bin',
    size: 1649312,
    date: '2025-08-11',
    prerelease: false,
    sha256: true,
    state: 'on_card',
  },
  {
    // from the manifest of a web installer: no size, date or notes
    target: 'espectrum',
    repo: 'https://example.com/firmware/espectrum/manifest.json',
    tag: '1.5',
    version: '1.5',
    asset: 'ESPectrum.1.5.bin',
    size: 0,
    date: '',
    prerelease: false,
    sha256: false,
    web: true,
    state: 'new',
  },
  {
    target: 'cpcesp',
    repo: 'EremusOne/CPCESP_alpha',
    tag: '0.85',
    version: '0.85',
    asset: 'CPCESP.0.85.bin',
    size: 926128,
    date: '2025-06-13',
    prerelease: false,
    sha256: true,
    state: 'on_card',
  },
  {
    target: 'cpcesp',
    repo: 'EremusOne/CPCESP_alpha',
    tag: '0.84.1',
    version: '0.84.1',
    asset: 'CPCESP.0.84.1.bin',
    size: 930096,
    date: '2024-07-07',
    prerelease: false,
    sha256: false,
    state: 'new',
    fit: 2, // it needs PSRAM: red, asked before it is downloaded
  },
].map((o, id) => ({ id, ...o }));
// test images: an ESPectrum and a CPCESP the database knows, one it does not, and a zip with the CPCESP
const image = seed => Buffer.concat([Buffer.from([0xe9, 4, 2, 0x20]), Buffer.alloc(200000, seed)]);
const knownZx = image(1),
  knownCpc = image(2),
  unknownImg = image(3);
const sha = b => crypto.createHash('sha256').update(b).digest('hex');
const db = [
  [sha(knownZx), 'espectrum', '1.5', 1, 1],
  [sha(knownCpc), 'cpcesp', '0.90.pr9', 1, 2],
];
let settings = {
  language: lang,
  theme: 'grafito',
  menu: 'list',
  autoboot: 3,
  screensaver: 5,
  verify: 1,
  video_sync: 1,
  joystick_sync: 1,
  board_sync: 1,
  start_msg_off: 0,
  loader_offer: 1,
  bluetooth: 1,
  bluetooth_share: 1,
  log: 0,
  prereleases: 0,
  update_check: 0,
  scan_seconds: 3,
};
let shots = ['screen-0001.bmp', 'screen-0002.bmp'];
const bmp = () => {
  const w = 32,
    h = 24,
    row = w * 3,
    b = Buffer.alloc(54 + row * h);
  b.write('BM');
  b.writeUInt32LE(b.length, 2);
  b.writeUInt32LE(54, 10);
  b.writeUInt32LE(40, 14);
  b.writeInt32LE(w, 18);
  b.writeInt32LE(h, 22);
  b.writeUInt16LE(1, 26);
  b.writeUInt16LE(24, 28);
  for (let i = 54; i < b.length; i += 3) {
    b[i] = 255;
    b[i + 1] = (i / 7) & 255;
  }
  return b;
};
// the whole card, for the explorer: path -> null (folder) or contents
let fault = {
  version: '1.0.0',
  elf: '0123456789abcdef',
  where: 'wifi',
  reason: 4,
  trace: 'core 0, exception 4, at 40081c65 40093739 400978a5 401b3d7a',
  count: 2,
};
const card = new Map([
  ['.loader', null],
  ['.loader/firmwares', null],
  ['loader.ini', Buffer.from('autoboot=3\n')],
  ['Games', null],
  ['Games/Manic Miner.tap', Buffer.alloc(41000, 7)],
  ['Games/Head over Heels.dsk', Buffer.alloc(194816, 1)],
  ['Games/Batman.z80', Buffer.alloc(30000, 2)],
  ['Games/notes.txt', Buffer.from('hi')],
  ['.mspx', null],
  ['.mspx/rom', null],
]);
const cardRo = p => /^\.loader(\/|$)/i.test(p);
const parentOf = p => (p.includes('/') ? p.slice(0, p.lastIndexOf('/')) : '');
let scanned = false,
  scanning = 0,
  loaded = 'espectrum/ESPectrum.1.4.11',
  logCleared = false,
  booted = '';
const idOf = (p, entry) =>
  p.split('/')[0] +
  '/' +
  (entry || p)
    .split('/')
    .pop()
    .replace(/[.][^.]*$/, '');
let version = `${CUR}`,
  down = 0; // down: the board is restarting until then (a new loader being installed)
// logos (/api/logo): those of the card, and a simple one built in for the built-in emulators
const logos = new Map();
// those of out/assets when tools/make_assets.js has run (IMG1: header and a byte per pixel), else a bar
const builtInLogo = key => {
  const f = path.join(ROOT, 'out/assets', key + '.img');
  if (!fs.existsSync(f)) return Buffer.from([73, 77, 71, 50, 40, 0, 12, 0, 240, 0xf3, 240, 0xf3]);
  const raw = fs.readFileSync(f),
    out = [73, 77, 71, 50, ...raw.subarray(4, 8)];
  for (let i = 8; i < raw.length;) {
    let n = 1;
    while (i + n < raw.length && n < 255 && raw[i + n] === raw[i]) n++;
    out.push(n, raw[i]);
    i += n;
  }
  return Buffer.from(out);
};
const logoOk = b => {
  if (b.length < 10 || b.toString('latin1', 0, 4) !== 'IMG2' || b.length % 2) return false;
  const w = b.readUInt16LE(4),
    h = b.readUInt16LE(6);
  let n = 0;
  for (let i = 8; i < b.length; i += 2) {
    if (!b[i]) return false;
    n += b[i];
  }
  return w >= 1 && h >= 1 && w <= 96 && h <= 32 && n === w * h;
};
const json = (res, code, body) => {
  res.writeHead(code, { 'Content-Type': 'application/json' });
  res.end(JSON.stringify(body));
};

// the settings of the emulators: the flash, and the copies of two versions (changed by the editor)
const NVS = {
  flash: [
    { s: 'storage', k: 'CenterH', t: 'i8', v: '0' },
    { s: 'storage', k: 'arch', t: 'str', v: '128K' },
    { s: 'storage', k: 'videomode', t: 'u8', v: '2' },
  ],
  'espectrum/ESPectrum.1.4.11': [
    { s: 'storage', k: 'CenterH', t: 'i8', v: '-2' },
    { s: 'storage', k: 'arch', t: 'str', v: '128K' },
    { s: 'storage', k: 'scanlines', t: 'u8', v: '1' },
    { s: 'storage', k: 'videomode', t: 'u8', v: '2' },
  ],
  'espectrum/ESPectrum.1.5.rc6': [{ s: 'espectrum', k: 'btKbdMAC', t: 'blob', v: '6 bytes, sha256 a1b2c3d4e5f6' }],
};
let nvsUndo = null;

const server = http.createServer((req, res) => {
  const u = new URL(req.url, 'http://x'),
    q = k => u.searchParams.get(k) || '';
  if (Date.now() < down) return req.socket.destroy();
  if (u.pathname === '/') {
    res.writeHead(200, { 'Content-Type': 'text/html; charset=utf-8' });
    return res.end(page);
  }
  if (u.pathname === '/api/info')
    return json(res, 200, {
      version,
      board: 'TTGO VGA32',
      psram: 4096,
      network: { ap: false, ssid: 'Home', rssi: -54 },
      loaded,
      shots: shots.length,
      lang: settings.language,
      free: 7.1e9,
      total: 7.9e9,
      emulators: [
        { key: 'espectrum', title: 'ESPectrum' },
        { key: 'cpcesp', title: 'CPCESP' },
        { key: 'mspx', title: 'MSPX' },
      ],
    });
  if (u.pathname === '/api/list')
    return json(
      res,
      200,
      [...files]
        .filter(([p]) => p.startsWith(q('emu') + '/'))
        .sort()
        .map(([p, [size, time, what]]) =>
          zips.has(p)
            ? { path: p, size, time, entries: zips.get(p).map(([name, size, ok, w]) => ({ name, size, ok, ...w })) }
            : { path: p, size, time, ...what, loaded: idOf(p) === loaded },
        ),
    );
  // the last fault of the loader (faultlog.h), deleted from the page
  if (u.pathname === '/api/fault') {
    if (req.method === 'POST' && q('op') === 'clear') fault = null;
    return json(res, 200, { fault });
  }
  if (u.pathname === '/api/stats')
    // the diagnosis panel: memory, load of the cores, the stacks closest to their end
    return json(res, 200, {
      ram: 114688,
      ramLargest: 65536,
      ramMin: 100352,
      psram: true,
      ps: 4089446,
      psLargest: 4063232,
      cpu: [12, 34],
      mhz: 240,
      levels: [0, 0, 1],
      stacks: [
        { name: 'httpd', free: 900 },
        { name: 'main', free: 2150 },
      ],
    });
  if (u.pathname === '/api/db') return json(res, 200, db);
  if (u.pathname === '/api/nvs') {
    const from = q('from');
    if (!from)
      return json(res, 200, [
        { id: 'flash', loaded },
        { id: 'espectrum/ESPectrum.1.4.11', prev: true },
        { id: 'espectrum/ESPectrum.1.5.rc6', prev: false },
      ]);
    if (!NVS[from]) return json(res, 404, { error: 'missing' });
    if (req.method === 'POST') {
      // the editor: op=save with the changes in the body, written at once (all sources alike here)
      if (q('op') === 'undo') {
        if (!nvsUndo) return json(res, 409, { error: 'nvsundo' });
        NVS.flash = nvsUndo;
        nvsUndo = null;
        return json(res, 200, {});
      }
      const parts = [];
      req.on('data', c => parts.push(c));
      req.on('end', () => {
        if (from === 'flash') nvsUndo = NVS[from].map(x => ({ ...x }));
        for (const line of Buffer.concat(parts).toString().split('\n').filter(Boolean)) {
          const [op, s, k, type, v] = line.split('\t');
          NVS[from] = NVS[from].filter(x => x.s !== s || x.k !== k);
          if (op === 'set') NVS[from].push({ s, k, t: type, v });
        }
        NVS[from].sort((a, b) => (a.s + a.k).localeCompare(b.s + b.k));
        json(res, 200, {});
      });
      return;
    }
    return json(res, 200, { undo: from === 'flash' && !!nvsUndo, settings: NVS[from] });
  }
  if (u.pathname === '/api/logo') {
    const key = q('emu');
    if (!EMU.includes(key)) return json(res, 400, { error: 'path' });
    if (req.method === 'GET') {
      const data = logos.get(key) || builtInLogo(key);
      res.writeHead(200, {
        'Content-Type': 'application/octet-stream',
        'X-Logo': logos.has(key) ? 'card' : 'built-in',
      });
      return res.end(data);
    }
    if (q('op') === 'delete') return logos.delete(key) ? json(res, 200, {}) : json(res, 404, { error: 'missing' });
    const parts = [];
    req.on('data', c => parts.push(c));
    return req.on('end', () => {
      const b = Buffer.concat(parts);
      if (!logoOk(b)) return json(res, 400, { error: 'logo' });
      logos.set(key, b);
      json(res, 200, {});
    });
  }
  if (u.pathname === '/api/sd') {
    const op = q('op'),
      at = q('path');
    if (req.method === 'GET' && op === 'list') {
      const dir = q('dir');
      if (dir && card.get(dir) !== null) return json(res, 404, { error: 'missing' });
      const out = [...card]
        .filter(([k]) => parentOf(k) === dir && k !== dir)
        .map(([k, v]) => ({
          name: k.split('/').pop(),
          ...(v === null ? { dir: true, size: 0 } : { size: v.length }),
          time: 1765000000,
        }))
        .sort((a, b) => (a.dir ? 0 : 1) - (b.dir ? 0 : 1) || a.name.toLowerCase().localeCompare(b.name.toLowerCase()));
      return json(res, 200, out);
    }
    if (req.method === 'GET' && op === 'get') {
      if (!card.get(at)) return json(res, 404, { error: 'missing' });
      res.writeHead(200, { 'Content-Disposition': `attachment; filename="${at.split('/').pop()}"` });
      return res.end(card.get(at));
    }
    if (cardRo(at) || (op === 'rename' && cardRo(q('to')))) return json(res, 400, { error: 'readonly' });
    if (op === 'upload') {
      const parts = [];
      req.on('data', d => parts.push(d));
      req.on('end', () => {
        if (card.has(at) && q('replace') !== '1') return json(res, 409, { error: 'exists' });
        const b = Buffer.concat(parts);
        if (zlib.crc32(b).toString(16).padStart(8, '0') !== q('crc')) return json(res, 422, { error: 'crc_net' });
        for (let d = parentOf(at); d; d = parentOf(d)) if (!card.has(d)) card.set(d, null);
        card.set(at, b);
        json(res, 200, {});
      });
      return;
    }
    if (op === 'mkdir') {
      if (card.has(at)) return json(res, 409, { error: 'exists' });
      card.set(at, null);
      return json(res, 200, {});
    }
    if (op === 'delete') {
      if (!card.has(at)) return json(res, 404, { error: 'missing' });
      for (const k of [...card.keys()]) if (k === at || k.startsWith(at + '/')) card.delete(k);
      return json(res, 200, {});
    }
    if (op === 'rename') {
      const to = q('to');
      if (!card.has(at)) return json(res, 404, { error: 'missing' });
      if (card.has(to)) return json(res, 409, { error: 'exists' });
      for (const k of [...card.keys()])
        if (k === at || k.startsWith(at + '/')) {
          card.set(to + k.slice(at.length), card.get(k));
          card.delete(k);
        }
      for (let d = parentOf(to); d; d = parentOf(d)) if (!card.has(d)) card.set(d, null);
      return json(res, 200, {});
    }
    return json(res, 400, { error: 'path' });
  }
  if (u.pathname === '/api/log' && req.method === 'GET') {
    res.writeHead(200, { 'Content-Type': 'text/plain' });
    return res.end(
      logCleared ? '' : '     913 ms  version 1.0.0, autoboot 3 s, video 1, try -1\n    2310 ms  boot keys: none\n',
    );
  }
  if (u.pathname === '/api/log' && req.method === 'POST') {
    logCleared = true;
    return json(res, 200, {});
  }
  if (u.pathname === '/api/boot') {
    // the menu flashes it after a restart; then=flash comes back to the WiFi mode with it loaded
    if (!files.has(q('path'))) return json(res, 404, { error: 'missing' });
    const id = idOf(q('path'), q('entry'));
    json(res, 200, { id, version: id.split('/')[1] });
    if (q('then') === 'boot') {
      booted = id;
      down = Date.now() + 3600000;
      return;
    }
    down = Date.now() + 3000;
    setTimeout(() => {
      loaded = id;
    }, 3000);
    return;
  }
  if (u.pathname === '/api/settings') {
    if (req.method === 'POST')
      for (const [k, v] of u.searchParams) if (k in settings) settings[k] = k === 'language' ? v : Number(v);
    return json(res, 200, settings);
  }
  if (u.pathname === '/api/shots') {
    if (!q('name'))
      return json(
        res,
        200,
        shots.map(name => ({ name, size: 230454, time: 1765000000 })),
      );
    if (!shots.includes(q('name'))) return json(res, 404, { error: 'missing' });
    if (req.method === 'POST') {
      shots = shots.filter(s => s !== q('name'));
      return json(res, 200, {});
    }
    res.writeHead(200, { 'Content-Type': 'image/bmp' });
    return res.end(bmp());
  }
  const entry = q('entry');
  if (entry && u.pathname === '/api/download') {
    const data = entryData(entry),
      packed = zlib.deflateRawSync(data);
    res.writeHead(200, {
      'X-Zip-Method': '8',
      'X-Zip-Size': String(data.length),
      'X-Zip-Crc': zlib.crc32(data).toString(16).padStart(8, '0'),
    });
    return res.end(packed);
  }
  if (entry && (u.pathname === '/api/delete' || u.pathname === '/api/rename')) {
    const list = zips.get(q('path')),
      i = list ? list.findIndex(e => e[0] === entry) : -1;
    if (i < 0) return json(res, 404, { error: 'missing' });
    if (u.pathname === '/api/delete') list.splice(i, 1);
    else if (list.some(e => e[0] === q('to'))) return json(res, 422, { error: 'zipedit' });
    else list[i][0] = q('to');
    if (!list.length) {
      zips.delete(q('path'));
      files.delete(q('path'));
    }
    return json(res, 200, {});
  }
  if (u.pathname === '/api/upload') {
    const p = q('path'),
      parts = [];
    req.on('data', d => parts.push(d));
    req.on('end', () => {
      const b = Buffer.concat(parts);
      if (!valid(p) || !/\.(bin|upg|zip)$/i.test(p)) return json(res, 400, { error: 'path' });
      if (files.has(p) && q('replace') !== '1') return json(res, 409, { error: 'exists' });
      if (/\.(bin|upg)$/i.test(p) && b[0] !== 0xe9) return json(res, 422, { error: 'content' });
      if (q('crc') && zlib.crc32(b).toString(16).padStart(8, '0') !== q('crc'))
        return json(res, 422, { error: 'crc_net' });
      const known = db.find(d => d[0] === sha(b));
      files.set(p, [
        b.length,
        Number(q('mtime')),
        known ? { v: known[2], stage: 4, check: 3, origin: known[4] } : { check: 1 },
      ]);
      json(res, 200, {});
    });
    return;
  }
  if (u.pathname === '/api/system') {
    const parts = [];
    req.on('data', d => parts.push(d));
    req.on('end', () => {
      const b = Buffer.concat(parts),
        text = (from, n) =>
          b
            .subarray(from, from + n)
            .toString()
            .replace(/\0.*$/s, '');
      const project = text(80, 32),
        v = text(48, 32);
      // the menu installs it after a restart and comes back to the WiFi mode with the new version
      if (project !== 'emu-loader-esp32') return json(res, 422, { error: 'project' });
      json(res, 200, { kind: 'loader', version: v });
      down = Date.now() + 3000;
      setTimeout(() => {
        version = v;
      }, 3000);
    });
    return;
  }
  if (u.pathname === '/api/github/scan') {
    // start=1 starts a search that takes two more questions (peek=1), with its steps
    if (q('start') === '1') {
      scanning = 2;
      scanned = true;
    }
    const running = q('peek') === '1' && scanning > 0 ? scanning-- > 0 : q('start') === '1';
    const steps = [
      { what: 'clock', repo: 'pool.ntp.org', state: 'done', bytes: 0, offers: 0, fresh: 0 },
      { what: 'loader', repo: 'bmo00/emu-loader-esp32', state: 'done', bytes: 21000, offers: 2, fresh: 2 },
      {
        what: 'espectrum',
        repo: 'EremusOne/ESPectrum',
        state: running ? 'working' : 'done',
        bytes: 46000,
        offers: 2,
        fresh: 1,
      },
      {
        what: 'espectrum',
        repo: 'https://example.com/firmware/espectrum/manifest.json',
        state: running ? 'waiting' : 'done',
        bytes: 300,
        offers: 1,
        fresh: 1,
      },
      {
        what: 'cpcesp',
        repo: 'EremusOne/CPCESP_alpha',
        state: running ? 'waiting' : 'done',
        bytes: 0,
        offers: 2,
        fresh: 1,
      },
    ];
    return json(res, 200, {
      running,
      fresh: offers.filter(o => o.state === 'new').length,
      offers: scanned ? offers : [],
      errors: [],
      steps,
    });
  }
  if (u.pathname === '/api/github/get') {
    const o = offers[Number(q('id'))];
    if (!o) return json(res, 404, { error: 'missing' });
    if (o.target === 'loader') {
      o.state = 'installed';
      json(res, 200, { done: 'update' });
      down = Date.now() + 3000;
      setTimeout(() => {
        version = o.version;
      }, 3000);
      return;
    }
    o.state = 'on_card';
    files.set(o.target + '/' + o.asset, [o.size, 1767000000, { v: o.version, stage: 4, check: 3, origin: 1 }]);
    return json(res, 200, { done: 'saved' });
  }
  if (u.pathname === '/api/delete')
    return files.delete(q('path')) ? json(res, 200, {}) : json(res, 404, { error: 'missing' });
  if (u.pathname === '/api/rename') {
    const from = q('path'),
      to = q('to');
    if (!valid(to)) return json(res, 400, { error: 'path' });
    if (files.has(to)) return json(res, 409, { error: 'exists' });
    files.set(to, files.get(from));
    files.delete(from);
    return json(res, 200, {});
  }
  json(res, 404, { error: 'missing' });
});

(async () => {
  await new Promise(r => server.listen(0, r));
  const url = `http://127.0.0.1:${server.address().port}/`;
  const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'web-preview-'));
  const put = (name, data) => {
    const f = path.join(tmp, name);
    fs.writeFileSync(f, data);
    return f;
  };
  const good = put('ESPectrum.1.5.bin', knownZx),
    cpc = put('CPCESP.0.90.pr9.bin', knownCpc);
  const mine = put('mine.bin', unknownImg),
    bad = put('notes.bin', 'hello');
  // app images: header, app description with version and project name
  const appImage = (project, v) => {
    const b = Buffer.alloc(4096);
    b[0] = 0xe9;
    b.writeUInt32LE(0xabcd5432, 32);
    b.write(v, 48);
    b.write(project, 80);
    return b;
  };
  // a new loader, and an image of something else
  const newLoader = put(`loader-${NEXT}.bin`, appImage('emu-loader-esp32', `${NEXT}`));
  const other = put(`network-${NEXT}.bin`, appImage('loader-network', `${NEXT}`));
  fs.mkdirSync(path.join(ROOT, 'out/preview'), { recursive: true });
  const browser = await chromium.launch();
  const p = await browser.newPage({ viewport: { width: 1000, height: 780 }, deviceScaleFactor: 2 });
  const errors = [];
  p.on('pageerror', e => {
    errors.push(e.message);
    if (process.env.DEBUG) console.log('pageerror', e.message);
  });
  p.on('dialog', d => {
    errors.push('native dialog: ' + d.message());
    d.dismiss();
  });
  const check = (ok, what) => {
    console.log((ok ? 'ok   ' : 'FAIL ') + what);
    if (!ok) process.exitCode = 1;
  };
  const paths = () => p.$$eval('#files .path', t => t.map(x => x.textContent));
  const shows = text =>
    p.waitForFunction(n => [...document.querySelectorAll('#files .path')].some(t => t.textContent === n), text);
  const gone = text =>
    p.waitForFunction(n => ![...document.querySelectorAll('#files .path')].some(t => t.textContent === n), text);
  // clicks go by selector, which waits for the element: the page draws its lists again after each
  // change, and a handle taken before that is of an element no longer there
  const rowSel = text => `#files .item:has(.path:text-is("${text}"))`;
  const row = text => p.$(rowSel(text));
  // answers the dialog of the page: fields filled in order, then yes or no
  const answer = async (yes, ...fields) => {
    await p.waitForSelector('#dlg[open]');
    const question = await p.textContent('#dq');
    const inputs = await p.$$('#dfields input, #dfields select');
    for (let i = 0; i < fields.length; i++)
      if (fields[i] !== null)
        await ((await inputs[i].evaluate(e => e.tagName)) === 'SELECT'
          ? inputs[i].selectOption(fields[i])
          : inputs[i].fill(fields[i]));
    await p.click(yes ? '#dyes' : '#dno');
    await p.waitForSelector('#dlg[open]', { state: 'detached' });
    return question;
  };
  const tab = n => p.click(`#tabs button:nth-child(${n})`);
  const toastText = () => p.$$eval('.toast', t => t.map(x => x.textContent).join(' | '));

  await p.goto(url);
  await p.waitForSelector('#files .item');
  await p.waitForSelector('#faultnote:not([hidden])');
  check(true, 'a line at the top when the loader stopped after a fault');
  check((await paths()).includes('Betas/ESPectrum.1.5.rc6.bin'), 'list with folders');
  check(
    (await p.$eval('#files .item:first-child .v', e => e.textContent)) === '1.5.rc6',
    'newest version first, by the version the board knows',
  );
  check(
    !!(await p.$('#files .item:has(.path:text-is("Stable/ESPectrum.1.4.11.bin")) .loaded')),
    'the loaded version is marked',
  );
  check(
    !!(await p.$('#files .item:has(.path:text-is("Beta/firmware-1.5pr2-1.5pr3.upg")) .cyan')),
    'an update file says what it updates',
  );
  check(!!(await p.$('#files svg.px title')), 'origin marks');
  check(
    (await p.textContent('#status')).includes('Home') && (await p.textContent('#status')).includes('TTGO VGA32'),
    'status of the board',
  );

  // uploads: recognised before sending
  await p.setInputFiles('#pick', [good]);
  await shows('ESPectrum.1.5.bin');
  check(true, 'a known image is recognised and sent at once');
  await p.setInputFiles('#pick', [mine]);
  await p.waitForSelector('#queue .q button');
  check((await p.textContent('#queue')).length > 0, 'an unknown image waits for a decision');
  await p.click('#queue .q button.main');
  await shows('mine.bin');
  check(true, 'an unknown image sent when asked');
  await p.setInputFiles('#pick', [bad]);
  await p.click('#queue .q button.main');
  await p.waitForSelector('#queue .q .bad');
  check(true, 'a file that is not an image is refused by the board and said so');
  await p.evaluate(() => {
    document.getElementById('queue').textContent = '';
  });
  await p.setInputFiles('#pick', [cpc]);
  await p.waitForSelector('#queue .q button');
  check((await p.textContent('#queue')).includes('CPCESP'), 'an image of another emulator is told');
  await p.click('#queue .q button.main');
  await p.waitForFunction(() => document.getElementById('queue').childElementCount === 0);
  check([...files.keys()].includes('cpcesp/CPCESP.0.90.pr9.bin'), 'sent to its own emulator');
  await p.setInputFiles('#pick', [good]);
  check((await answer(true)).includes('ESPectrum.1.5.bin'), 'replacing asked in a dialog of the page');
  await p.waitForFunction(() => document.getElementById('queue').childElementCount === 0);
  check((await toastText()).length > 0, 'saved, said in a message');

  // rename and delete from the menu of a row, with the dialogs of the page
  await p.click(`${rowSel('Stable/ESPectrum.1.4.11.bin')} .menu > button`);
  await p.click(`${rowSel('Stable/ESPectrum.1.4.11.bin')} .pop .act-ren`);
  await answer(true, 'ESPectrum.1.4.11.bin', 'Betas');
  await shows('Betas/ESPectrum.1.4.11.bin');
  check(true, 'moved to another folder');
  await p.click(`${rowSel('mine.bin')} .menu > button`);
  await p.click(`${rowSel('mine.bin')} .pop .act-erase`);
  check((await answer(true)).includes('mine'), 'deleting asked');
  await gone('mine.bin');
  check(true, 'deleted');
  await p.fill('#search', '1.5');
  check(
    (await paths()).every(x => x.includes('1.5')),
    'search',
  );
  await p.fill('#search', '');
  await p.dispatchEvent('#search', 'input');

  // a version of the card flashed from the page, staying in the WiFi mode
  const isLoaded = name =>
    p.evaluate(
      n =>
        [...document.querySelectorAll('#files .item')].some(
          i => i.querySelector('.path') && i.querySelector('.path').textContent === n && i.querySelector('.loaded'),
        ),
      name,
    );
  await p.click(`${rowSel('Betas/ESPectrum.1.5.rc6.bin')} .menu > button`);
  await p.click(`${rowSel('Betas/ESPectrum.1.5.rc6.bin')} .pop .act-flash`);
  await answer(true);
  await p.waitForFunction(
    n =>
      [...document.querySelectorAll('#files .item')].some(
        i => i.querySelector('.path') && i.querySelector('.path').textContent === n && i.querySelector('.loaded'),
      ),
    'Betas/ESPectrum.1.5.rc6.bin',
    { timeout: 40000 },
  );
  check(
    loaded === 'espectrum/ESPectrum.1.5.rc6' && (await isLoaded('Betas/ESPectrum.1.5.rc6.bin')),
    'flashed from the page, back in the WiFi mode with it loaded',
  );
  check(!(await p.isVisible('#banner')), 'no banner once it is back');

  // logo of the emulator: an image of the computer fitted and saved, then removed
  await p.waitForFunction(() => document.getElementById('logoset').textContent);
  check(!(await p.isVisible('#logodel')), 'the logo built in cannot be removed');
  await p.setInputFiles('#logopick', [path.join(ROOT, 'docs/images/menu.png')]);
  await p.waitForSelector('#logodel:not([hidden])');
  const lg = logos.get('espectrum');
  check(
    !!lg &&
      logoOk(lg) &&
      lg.readUInt16LE(4) <= 92 &&
      lg.readUInt16LE(6) <= 28 &&
      (lg.readUInt16LE(4) === 92 || lg.readUInt16LE(6) === 28),
    'an image fitted in 92x28 and saved as a logo',
  );
  await p.click('#logodel');
  await p.waitForSelector('#logodel', { state: 'hidden' });
  check(!logos.has('espectrum'), 'logo removed');

  // picture: a transfer in progress
  await p.evaluate(() => {
    const row = document.createElement('div');
    row.className = 'q';
    row.innerHTML =
      '<div>ESPectrum.1.5.rc7.bin — <span class="ok">ESPectrum 1.5.rc7</span></div><progress max="1" value="0.4"></progress><div class="count">620 KB / 1.5 MB · 124 KB/s</div>';
    document.getElementById('queue').append(row);
  });
  await p.evaluate(() => {
    document.getElementById('toasts').textContent = '';
  });
  await p.screenshot({ path: path.join(ROOT, `out/preview/web-${lang}.png`), fullPage: true });
  await p.evaluate(() => {
    document.getElementById('queue').textContent = '';
  });

  // entries of a zip
  await p.click('#emus button:nth-child(2)');
  await p.waitForSelector('#files .item.zip');
  check(true, 'emulators');
  await p.click('#files .item.zip:has-text("all.zip") button.v');
  await shows('Prereleases/CPCESP.0.90.pr4.bin');
  check(true, 'zip opened as a subtree');
  const [dl] = await Promise.all([
    p.waitForEvent('download'),
    p.click(`${rowSel('Prereleases/CPCESP.0.90.pr5.bin')} .acts > button`),
  ]);
  const got = fs.readFileSync(await dl.path());
  check(
    dl.suggestedFilename() === 'CPCESP.0.90.pr5.bin' && got.equals(entryData('Prereleases/CPCESP.0.90.pr5.bin')),
    'entry downloaded, decompressed and checked by the page',
  );
  await p.click(`${rowSel('Prereleases/CPCESP.0.90.pr4.bin')} .menu > button`);
  await p.click(`${rowSel('Prereleases/CPCESP.0.90.pr4.bin')} .pop .act-ren`);
  await answer(true, 'Old/CPCESP.0.90.pr4.bin');
  await shows('Old/CPCESP.0.90.pr4.bin');
  check(true, 'entry renamed');
  await p.click(`${rowSel('readme.txt')} .menu > button`);
  await p.click(`${rowSel('readme.txt')} .pop .act-erase`);
  await answer(true);
  await gone('readme.txt');
  check(true, 'entry deleted');
  await p.evaluate(() => {
    document.getElementById('toasts').textContent = '';
  });
  await p.screenshot({ path: path.join(ROOT, `out/preview/web-zip-${lang}.png`) });
  await p.click('#emus button:nth-child(1)');

  // the explorer of the card
  await tab(2);
  await p.waitForSelector('#sdlist .item');
  const names = () => p.$$eval('#sdlist .item .what', w => w.map(x => x.textContent));
  check((await names()).join('|') === '.loader|.mspx|Games|loader.ini', 'the card, folders first');
  check(
    (await p.textContent('#sdlist .item:has-text(".loader")')).includes(await p.evaluate(() => T.readonly[lang])),
    'the files of the loader, read only',
  );
  await p.click('#sdlist button.name:text-is("Games")');
  await p.waitForSelector('#sdlist .item:has-text("Manic Miner.tap")');
  check((await p.textContent('#crumbs')).includes('Games'), 'into a folder, with its path');
  const fmt = name =>
    p.$eval(`#sdlist .item:has-text("${name}")`, i => (i.querySelector('.fmt') || { textContent: '' }).textContent);
  check(
    (await fmt('Manic Miner.tap')).includes('ESPectrum') &&
      (await fmt('Head over Heels.dsk')).includes('CPCESP') &&
      (await fmt('Head over Heels.dsk')).includes('ESPectrum 1.5+') &&
      (await fmt('notes.txt')) === '',
    'the emulators that read each file',
  );
  await p.click('#t_formats');
  await p.waitForSelector('#fmtable table');
  check((await p.$$('#fmtable tr')).length > 10, 'table of the files each emulator reads');
  await p.evaluate(() => {
    document.getElementById('toasts').textContent = '';
  });
  await p.screenshot({ path: path.join(ROOT, `out/preview/web-formats-${lang}.png`), fullPage: true });
  await p.click('#t_formats');
  await p.click('#sdnew');
  await answer(true, 'Spectrum');
  await p.waitForSelector('#sdlist button.name:text-is("Spectrum")');
  check(card.get('Games/Spectrum') === null, 'folder made');
  await p.click('#sdlist button.name:text-is("Spectrum")');
  await p.waitForSelector('#sdlist .hint');
  await p.setInputFiles('#sdpick', [mine, bad]);
  await p.waitForSelector('#sdlist .item:has-text("notes.bin")');
  check(
    card.has('Games/Spectrum/mine.bin') && card.get('Games/Spectrum/notes.bin').toString() === 'hello',
    'any file uploaded where the explorer is',
  );
  await p.click('#sdlist .item:has-text("notes.bin") .menu > button');
  await p.click('#sdlist .item:has-text("notes.bin") .pop .act-ren');
  await answer(true, 'readme.txt');
  await p.waitForSelector('#sdlist .item:has-text("readme.txt")');
  check(card.has('Games/Spectrum/readme.txt'), 'renamed in its folder');
  await p.click('#sdlist .item:has-text("readme.txt") .menu > button');
  await p.click('#sdlist .item:has-text("readme.txt") .pop .act-ren');
  await answer(true, 'Docs/readme.txt');
  await p.waitForFunction(
    () => ![...document.querySelectorAll('#sdlist .item')].some(i => i.textContent.includes('readme.txt')),
  );
  check(card.has('Docs/readme.txt'), 'moved by a path from the root');
  const [got2] = await Promise.all([p.waitForEvent('download'), p.click('#sdlist .item:has-text("mine.bin") a')]);
  check(fs.readFileSync(await got2.path()).equals(unknownImg), 'a file downloaded');
  await p.click('#crumbs button:nth-child(3)');
  await p.waitForSelector('#sdlist .item:has-text("Manic Miner.tap")');
  await p.click('#sdlist .item:has(button.name:text-is("Spectrum")) .menu > button');
  await p.click('#sdlist .item:has(button.name:text-is("Spectrum")) .pop .act-erase');
  check((await answer(true)).includes('Spectrum'), 'deleting a folder asked');
  await p.waitForFunction(
    () => ![...document.querySelectorAll('#sdlist button.name')].some(b => b.textContent === 'Spectrum'),
  );
  check(![...card.keys()].some(k => k.startsWith('Games/Spectrum')), 'folder deleted with what it held');
  await p.click('#crumbs button:first-child');
  await p.click('#sdlist button.name:text-is(".loader")');
  await p.waitForSelector('#sdlist .item:has-text("firmwares")');
  check((await p.isDisabled('#sdup')) && (await p.isDisabled('#sdnew')), 'nothing changed inside /.loader');
  await p.click('#crumbs button:first-child');
  await p.waitForSelector('#sdlist .item:has-text("Games")');
  await p.evaluate(() => {
    document.getElementById('toasts').textContent = '';
  });
  await p.screenshot({ path: path.join(ROOT, `out/preview/web-sd-${lang}.png`), fullPage: true });

  // versions on GitHub: search, by what they are for, get one, get all the new ones
  await tab(3);
  await p.click('#vscan');
  await p.waitForSelector('#vlist .offer');
  check(
    (await p.$$eval('#vlist h4', h => h.map(x => x.firstChild.textContent.trim()))).join('|') ===
      'Loader|ESPectrum|ESPectrum|CPCESP',
    'versions grouped by what they are for and where they come from',
  );
  check((await p.textContent('#tabs')).includes('4'), 'news counted on the tab');
  const web = await p.$('#vlist .offer:has-text("ESPectrum.1.5.bin")');
  check(
    (await p.textContent('#vlist')).includes('example.com') &&
      !(await web.$('a')) &&
      !(await web.textContent()).includes('0 B'),
    'a version from a web installer: its site, no notes, no size',
  );
  await p.evaluate(() => {
    document.getElementById('toasts').textContent = '';
  });
  await p.screenshot({ path: path.join(ROOT, `out/preview/web-versions-${lang}.png`), fullPage: true });
  // a version the board cannot run (it needs PSRAM): in red, and asked before it is downloaded
  const unfit = await p.$('#vlist .offer:has-text("CPCESP.0.84.1.bin")');
  check(
    !!(await unfit.$('.v.fit-no')) && !!(await unfit.$('.st.fit-no')),
    'a version that does not suit the board is red',
  );
  await p.click('#vlist .offer:has-text("CPCESP.0.84.1.bin") button');
  await p.waitForSelector('#dlg[open]');
  check(/PSRAM/.test(await p.textContent('#dsub')), 'it says why before downloading it');
  await p.click('#dyes');
  await p.waitForFunction(() => document.querySelectorAll('.toast').length > 0);
  check(offers[5].state === 'on_card' && files.has('cpcesp/CPCESP.0.84.1.bin'), 'emulator version saved to its folder');
  // by selector: the list is drawn again after the download before, and a handle of it would be stale
  await p.click('#vlist .offer:has-text("ESPectrum.1.4.15.bin") button');
  await p.waitForFunction(() =>
    /ESPectrum.1.4.15/.test([...document.querySelectorAll('.toast')].map(t => t.textContent).join()),
  );
  check(offers[1].state === 'on_card', 'another one');

  // the loader tab: its settings first, then the other parts
  const part = n => p.click(`#subtabs button:nth-child(${n})`);
  await tab(4);
  await p.waitForSelector('#settings .set');
  check(await p.isHidden('#l_update'), 'the loader tab opens on its settings');
  if (lang !== 'en')
    check(
      !(await p.textContent('#set_autoboot')).includes('off') && (await p.$$('#settings .setsec')).length === 6,
      'settings in six sections, values in the language of the page',
    );
  await p.evaluate(() => {
    document.getElementById('toasts').textContent = '';
    // a setting the documentation does not show
    document.getElementById('set_easter_eggs').closest('.set').hidden = true;
  });
  await p.screenshot({ path: path.join(ROOT, `out/preview/web-loader-${lang}.png`), fullPage: true });
  await p.evaluate(() => {
    document.getElementById('set_easter_eggs').closest('.set').hidden = false;
  });
  await part(3);

  // settings of the emulators: one source, then the differences with another
  await p.waitForFunction(() => document.getElementById('nvsb').options.length > 2);
  await p.click('#nvsshow');
  await p.waitForSelector('#nvsout table');
  check((await p.$$('#nvsout tr')).length === 5, 'settings of the emulator loaded, and a row for a new key');
  // the editor: a value out of its range cannot be saved; a right one, a deletion and a new key can
  const fields = await p.$$('#nvsout tr:not(.new) td input, #nvsout tr:not(.new) td select');
  await fields[2].fill('300');
  check(await p.$eval('#nvsout .nvsbar .main', b => b.disabled), 'a value out of its range is not saved');
  await fields[2].fill('1');
  await p.click('#nvsout tr:nth-child(2) .icon');
  await p.fill('#nvsout tr.new td:nth-child(2) input', 'scanlines');
  await p.fill('#nvsout tr.new td:nth-child(4) input', '1');
  await p.click('#nvsout tr.new .icon');
  check((await p.textContent('#nvsout .nvsbar .main')).includes('3'), 'three changes to save');
  await p.screenshot({ path: path.join(ROOT, `out/preview/web-nvsedit-${lang}.png`), fullPage: true });
  await p.click('#nvsout .nvsbar .main');
  await p.waitForFunction(() => {
    const s = document.getElementById('nvsout').textContent;
    return s.includes('scanlines') && !s.includes('CenterH');
  });
  check(true, 'the changes are saved');
  await p.click('#nvsout .nvsbar button:nth-child(3)');
  await p.waitForFunction(() => !document.getElementById('nvsout').textContent.includes('scanlines'));
  check(true, 'undo puts the settings back');
  await p.selectOption('#nvsb', 'espectrum/ESPectrum.1.4.11');
  await p.click('#nvscmp');
  await p.waitForSelector('#nvsout .added');
  const diff = await p.$$eval('#nvsout tr', rows => rows.map(r => r.className));
  check(
    diff.filter(c => c === 'changed').length === 1 && diff.filter(c => c === 'added').length === 1,
    'differences of two sources',
  );
  check((await p.textContent('#nvsout')).includes('2'), 'the settings that are the same are counted');
  await p.screenshot({ path: path.join(ROOT, `out/preview/web-nvs-${lang}.png`), fullPage: true });

  // the update part: a new version on GitHub
  await part(4);
  await p.waitForSelector('#sysnew button');
  check((await p.textContent('#sysnew')).includes(NEXT), 'new loader offered on the loader tab');
  check(
    (await p.textContent('#loadernotice')).includes(NEXT) && !(await p.$eval('#loadernotice', n => n.hidden)),
    'notice of the new loader at the top of the page',
  );
  await p.click('#sysnew button');
  await p.waitForFunction(v => document.getElementById('ver').textContent.includes(v), NEXT, { timeout: 30000 });
  await p.waitForFunction(() => document.querySelectorAll('#sysstate .ok').length === 3, null, { timeout: 30000 });
  check(version === NEXT, 'loader from GitHub: the page waits for the restart');
  version = CUR;

  // update of the loader with a file
  await p.setInputFiles('#syspick', bad);
  await p.waitForSelector('#sysstate.bad');
  check(true, 'other files refused before sending');
  await p.setInputFiles('#syspick', other);
  await p.waitForSelector('#sysstate.bad');
  check(true, 'an app that is not the loader refused before sending');
  await p.setInputFiles('#syspick', newLoader);
  const q = await answer(true);
  check(q.includes(CUR) && q.includes(NEXT), 'loader update asked with versions');
  await p.waitForFunction(() => document.querySelectorAll('#sysstate .ok').length === 3, null, { timeout: 30000 });
  check(true, 'the page waits for the restart');

  // settings, then the log and the screenshots of the diagnosis part
  await part(1);
  await p.waitForSelector('#set_bluetooth');
  await p.uncheck('#set_bluetooth');
  await p.waitForFunction(() => document.querySelectorAll('.toast').length > 0);
  check(settings.bluetooth === 0, 'a setting saved');
  await p.selectOption('#set_autoboot', '10');
  await p.waitForFunction(() => true);
  await new Promise(r => setTimeout(r, 300));
  check(settings.autoboot === 10, 'a value saved');
  await part(2);
  // the last fault: what a report needs, ready to copy, and where to report it
  await p.waitForSelector('#fault:not([hidden])');
  const report = await p.inputValue('#faulttext');
  check(
    report.includes('1.0.0 (ELF 0123456789abcdef)') &&
      report.includes('40081c65 40093739') &&
      report.includes('WiFi mode'),
    'the last fault, ready to copy',
  );
  check(
    (await p.getAttribute('#faultissue', 'href')).startsWith('https://github.com/bmo00/emu-loader-esp32/issues/new?') &&
      (await p.getAttribute('#faultdebug', 'href')).endsWith('/v1.0.0/debug-1.0.0.zip'),
    'reported on GitHub, with the debug files of its version',
  );
  await p.screenshot({ path: path.join(ROOT, `out/preview/web-fault-${lang}.png`), fullPage: true });
  await p.click('#faultclear');
  await p.waitForSelector('#fault[hidden]', { state: 'attached' });
  check(fault === null && (await p.isHidden('#faultnote')), 'the fault deleted');
  await p.waitForFunction(() => document.getElementById('logbox').value.includes('version 1.0.0'));
  await p.waitForFunction(() => document.getElementById('stats').textContent.includes('112K/64K'));
  check(
    (await p.textContent('#stats')).includes('httpd') && (await p.$$('#stats .warn')).length === 1,
    'diagnosis panel live, the stack that runs short in amber',
  );
  check(true, 'the log in its box');
  await p.waitForSelector('#shots figure');
  check((await p.$$('#shots figure')).length === 2, 'screenshots listed');
  check(
    (await p.$$('#shots figure a[download]')).length === 2 && !(await p.$('#shots figure > a')),
    'a download link by each screenshot, the picture is not one',
  );
  await p.click('#shots figure img');
  await p.waitForSelector('#shotview[open]');
  check((await p.$eval('#shotimg', i => i.getBoundingClientRect().width)) > 400, 'a screenshot opens enlarged');
  await p.screenshot({ path: path.join(ROOT, `out/preview/web-shot-${lang}.png`) });
  await p.click('#shotclose');
  await p.waitForSelector('#shotview:not([open])', { state: 'attached' });
  await p.click('#shots figure button');
  await answer(true);
  await p.waitForFunction(() => document.querySelectorAll('#shots figure').length === 1);
  check(shots.length === 1, 'screenshot deleted');
  await p.click('#logclear');
  await answer(true);
  for (let i = 0; i < 50 && !logCleared; i++) await new Promise(r => setTimeout(r, 100));
  check(logCleared, 'log cleared');
  await p.waitForFunction(() => !document.getElementById('logbox').value.includes('version 1.0.0'));
  check(true, 'the box shows the log cleared');

  // the same on a phone: nothing wider than the screen
  await tab(1);
  await p.waitForSelector('#files .item');
  await p.setViewportSize({ width: 390, height: 844 });
  check(await p.evaluate(() => document.documentElement.scrollWidth <= 392), 'no horizontal scroll on a phone');
  await p.evaluate(() => {
    document.getElementById('toasts').textContent = '';
  });
  await p.screenshot({ path: path.join(ROOT, `out/preview/web-phone-${lang}.png`), fullPage: true });
  await p.setViewportSize({ width: 1000, height: 780 });

  // a version started from the page: the board leaves the WiFi mode, the page says so
  await p.click(`${rowSel('Betas/ESPectrum.1.4.11.bin')} .menu > button`);
  await p.click(`${rowSel('Betas/ESPectrum.1.4.11.bin')} .pop .act-boot`);
  await answer(true);
  await p.waitForSelector('#banner.on');
  check(
    booted === 'espectrum/ESPectrum.1.4.11' && (await p.textContent('#banner')).includes('1.4.11'),
    'booted from the page, said in the banner',
  );

  check(errors.length === 0, 'no script errors, no native dialogs ' + errors.join(' '));
  await browser.close();
  server.close();
  fs.rmSync(tmp, { recursive: true });
})().catch(e => {
  console.error(e.stack);
  process.exit(1);
});
