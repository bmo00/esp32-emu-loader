// Renders the menu on the PC, using the real strings, artwork and FabGL fonts.
// It mirrors the layout of main/ui.cpp; it is a simulation, not a hardware capture.
// Needs out/assets (make_assets.js and extra_logos.js) and components/fabgl. Output: out/preview/*.png
const fs = require('fs');
const path = require('path');
const { chromium } = require('playwright');
const ROOT = path.join(__dirname, '..');
const read = p => fs.readFileSync(path.join(ROOT, p));
// the version the screens show: version.txt, or PREVIEW_VERSION (README screenshots of a release)
const VERSION = process.env.PREVIEW_VERSION || read('version.txt').toString().trim();

const LANGS = ['en', 'es', 'pt', 'it', 'fr'];
const i18n = read('main/i18n.h').toString();
const names = i18n.match(/enum Str \{([\s\S]*?)S_COUNT/)[1].match(/S_\w+/g);
const table = i18n.slice(i18n.indexOf('STRINGS['));
const rows = [...table.matchAll(/^\s*\{ ((?:"[^"]*",?\s*)+)\},/gm)].map(m =>
  [...m[1].matchAll(/"([^"]*)"/g)].map(s => s[1]),
);
const STR = Object.fromEntries(names.map((n, i) => [n, rows[i]]));
// strings of the WiFi mode
const netI18n = read('main/net/net_i18n.h').toString();
const netNames = netI18n.match(/enum NStr \{([\s\S]*?)N_COUNT/)[1].match(/N_\w+/g);
const netRows = [...netI18n.slice(netI18n.indexOf('NSTRINGS[')).matchAll(/^\s*\{ ((?:"[^"]*",?\s*)+)\},/gm)].map(m =>
  [...m[1].matchAll(/"([^"]*)"/g)].map(s => s[1]),
);
netNames.forEach((n, i) => {
  STR[n] = netRows[i];
});

function font(name, w, h) {
  const src = read(`components/fabgl/src/fonts/${name}.h`).toString();
  const body = src.match(/_DATA\[\] = \{([\s\S]*?)\};/)[1].replace(/\/\/.*$/gm, '');
  return { w, h, data: body.match(/0x[0-9a-f]+/gi).map(Number) };
}
const BIG = font('font_8x13', 8, 13),
  SMALL = font('font_6x10', 6, 10);
function img(name) {
  const b = read(`out/assets/${name}.img`);
  return { w: b.readUInt16LE(4), h: b.readUInt16LE(6), data: b.subarray(8) };
}

// the parts of the screens in the colours of the theme (screen.h, Theme); set by setTheme
let BLACK, WHITE, GREY, DARK, CYAN, AMBER, DIM, SELTEXT, SELLINE, PANEL, BAR, BARLINE, T;
const RED = [255, 0, 0],
  YELLOW = [255, 255, 0],
  GREEN = [0, 255, 0],
  INK = [0, 0, 0],
  PURE_WHITE = [255, 255, 255],
  PURE_AMBER = [255, 170, 0],
  LGREEN = [85, 255, 85];
// as THEMES in main/screen.cpp: bg, text, sub, sel, selText, selLine, accent, hi, line, bar, barLine, panel
const THEMES = {
  grafito: {
    c: [
      [0, 0, 0],
      [255, 255, 255],
      [170, 170, 170],
      [0, 85, 170],
      [255, 255, 255],
      [0, 255, 255],
      [0, 255, 255],
      [255, 170, 0],
      [85, 85, 85],
      [0, 0, 0],
      [85, 85, 85],
      [0, 0, 0],
    ],
  },
  noche: {
    c: [
      [0, 0, 85],
      [255, 255, 255],
      [170, 170, 255],
      [85, 0, 170],
      [255, 255, 255],
      [255, 85, 255],
      [255, 85, 255],
      [255, 255, 0],
      [85, 85, 170],
      [0, 0, 0],
      [85, 85, 255],
      [0, 0, 0],
    ],
  },
  grises: {
    grey: true,
    c: [
      [0, 0, 0],
      [255, 255, 255],
      [170, 170, 170],
      [85, 85, 85],
      [255, 255, 255],
      [255, 255, 255],
      [255, 255, 255],
      [255, 255, 255],
      [85, 85, 85],
      [0, 0, 0],
      [170, 170, 170],
      [0, 0, 0],
    ],
  },
  spectrum: {
    stripes: [
      [255, 0, 0],
      [255, 255, 0],
      [0, 255, 0],
      [0, 255, 255],
    ],
    diagonal: true,
    c: [
      [0, 0, 0],
      [255, 255, 255],
      [170, 170, 170],
      [0, 0, 170],
      [255, 255, 255],
      [255, 255, 255],
      [0, 255, 255],
      [255, 255, 0],
      [0, 0, 255],
      [0, 0, 0],
      [0, 0, 170],
      [0, 0, 0],
    ],
  },
  amstrad: {
    stripes: [
      [255, 0, 0],
      [0, 255, 0],
      [0, 85, 255],
    ],
    c: [
      [0, 0, 170],
      [255, 255, 0],
      [255, 255, 170],
      [0, 0, 85],
      [255, 255, 0],
      [255, 255, 0],
      [255, 255, 0],
      [255, 170, 0],
      [85, 85, 255],
      [0, 0, 85],
      [0, 0, 85],
      [0, 0, 85],
    ],
  },
  msx: {
    c: [
      [85, 85, 255],
      [255, 255, 255],
      [255, 255, 255],
      [0, 0, 170],
      [255, 255, 255],
      [255, 255, 255],
      [85, 255, 255],
      [255, 255, 85],
      [170, 170, 255],
      [0, 0, 170],
      [0, 0, 170],
      [0, 0, 170],
    ],
  },
};
function setTheme(name) {
  T = THEMES[name];
  [BLACK, WHITE, GREY, DARK, SELTEXT, SELLINE, CYAN, AMBER, DIM, BAR, BARLINE, PANEL] = T.c;
}
setTheme(process.env.PREVIEW_THEME || 'grafito');
// Screen ink(): in grey themes every colour is one of four greys
const ink = c => {
  if (!T.grey) return c;
  const v = Math.floor((Math.floor((c[0] * 30 + c[1] * 59 + c[2] * 11) / 100) + 42) / 85) * 85;
  return [v, v, v];
};

function screen(lang) {
  const px = Buffer.alloc(320 * 240 * 3);
  const set = (x, y, c) => {
    if (x >= 0 && x < 320 && y >= 0 && y < 240) px.set(ink(c), (y * 320 + x) * 3);
  };
  const fill = (x, y, w, h, c) => {
    for (let j = 0; j < h; j++) for (let i = 0; i < w; i++) set(x + i, y + j, c);
  };
  fill(0, 0, 320, 240, BLACK); // Screen::clear: the background of the theme
  const box = (x, y, w, h, f, b, t = 1) => {
    fill(x, y, w, h, b);
    fill(x + t, y + t, w - 2 * t, h - 2 * t, f);
  };
  const text = (x, y, s, c, small) => {
    const f = small ? SMALL : BIG;
    [...s].forEach((ch, n) => {
      const code = ch.charCodeAt(0);
      for (let j = 0; j < f.h; j++)
        for (let i = 0; i < f.w; i++) if (f.data[code * f.h + j] & (0x80 >> i)) set(x + n * f.w + i, y + j, c);
    });
  };
  const centered = (cx, y, s, c, small) => text(cx - Math.floor((s.length * (small ? 6 : 8)) / 2), y, s, c, small);
  // text drawn only between x0 and x1 (the scroller of the models)
  const clipped = (x, y, s, c, x0, x1) => {
    [...s].forEach((ch, n) => {
      const code = ch.charCodeAt(0);
      for (let j = 0; j < SMALL.h; j++)
        for (let i = 0; i < SMALL.w; i++) {
          const px = x + n * SMALL.w + i;
          if (px >= x0 && px < x1 && SMALL.data[code * SMALL.h + j] & (0x80 >> i)) set(px, y + j, c);
        }
    });
  };
  const image = (x, y, m) => {
    for (let j = 0; j < m.h; j++)
      for (let i = 0; i < m.w; i++) {
        const p = m.data[j * m.w + i];
        if (p >> 6) set(x + i, y + j, [(p & 3) * 85, ((p >> 2) & 3) * 85, ((p >> 4) & 3) * 85]);
      }
  };
  const tri = (cx, cy, dir, c) => {
    for (let i = 0; i < 5; i++) {
      const o = dir === 0 || dir === 2 ? i - 2 : 2 - i;
      if (dir < 2) fill(cx + o, cy - i, 1, 2 * i + 1, c);
      else fill(cx - i, cy + o, 2 * i + 1, 1, c);
    }
  };
  const tr = s => STR[s][LANGS.indexOf(lang)];
  return { px, fill, box, text, centered, clipped, image, tri, tr, lang };
}

// Screen::header: the bar at the top (theme Grafito)
function header(s, right, color = PURE_AMBER) {
  s.fill(0, 0, 320, 22, BAR);
  s.fill(0, 22, 320, 1, BARLINE);
  s.fill(6, 4, 14, 11, CYAN);
  s.fill(8, 6, 10, 5, BAR);
  s.fill(9, 15, 8, 3, CYAN);
  for (let i = 0; i < 4; i++) s.fill(10 + i * 2, 16, 1, 2, BAR);
  s.text(26, 5, 'EMU', CYAN);
  s.text(54, 5, 'LOADER', WHITE);
  s.text(106, 7, 'ESP32', GREY, true);
  // at the right, up to 29 small characters; the stripes of the theme where they leave room
  const r = right && right.length > 29 ? right.slice(0, 28) + '~' : right || '';
  if (314 - r.length * 6 >= 190)
    (T.stripes || []).forEach((c, i) => {
      for (let j = 0; j < 16; j++) s.fill(142 + i * 7 + (T.diagonal ? 15 - j : 0), 3 + j, 5, 1, c);
    });
  if (r) s.text(314 - r.length * 6, 7, r, color, true);
}

// Same version rules as main/catalog.cpp
const numbers = s => {
  const m = s.match(/^\d+(\.\d+)*/);
  return m ? m[0].split('.').map(Number) : [];
};
function parseVersion(v) {
  const s = v.toLowerCase();
  const k = { release: numbers(s), pre: [], stage: 4, hotfix: Number((s.match(/hotfix(\d+)/) || [])[1] || 0) };
  const tags = ['alpha', 'beta', 'pr', 'rc'];
  for (let i = 0; i < 4; i++) {
    const p = s.indexOf(tags[i]);
    if (p >= 0) {
      k.stage = i;
      k.pre = numbers(s.slice(p + tags[i].length));
      break;
    }
  }
  return k;
}
const cmpList = (a, b) => {
  for (let i = 0; i < Math.min(a.length, b.length); i++) if (a[i] !== b[i]) return a[i] - b[i];
  return a.length - b.length;
};
function newerFirst(a, b) {
  const x = parseVersion(a),
    y = parseVersion(b);
  return (
    cmpList(y.release, x.release) ||
    y.stage - x.stage ||
    cmpList(y.pre, x.pre) ||
    y.hotfix - x.hotfix ||
    a.length - b.length ||
    (a < b ? -1 : 1)
  );
}

const SAMPLE = {
  // file names used for the preview
  espectrum: `1.0beta1 1.0beta2 1.0beta3 1.0beta4 1.0beta5.1 1.0beta5.2 1.0beta5.3 1.0beta5 1.0rc1 1.0rc1.1.villena
    1.0rc1.villena 1.0rc2 1.0rc3 1.3.pr3 1.3.pr6 1.4.pr1 1.5.pr1 1.5.pr2 1.5.pr3 1.5.pr4 1.5.rc1 1.5.rc2.1 1.5.rc3 1.5.rc4
    1.5.rc5 1.5.rc6 1.0 1.1 1.2 1.3.2 1.4.11`.split(/\s+/),
  cpcesp: [
    '0.84',
    '0.84.1 alpha',
    '0.85',
    '0.85.pr1',
    '0.85.pr2',
    '0.85.pr3',
    '0.86.pr1',
    '0.90.pr1.1',
    '0.90.pr1.2',
    '0.90.pr1',
    '0.90.pr2',
    '0.90.pr3',
    '0.90.pr4',
    '0.90.pr5',
    '0.90.pr8',
    '0.90.pr9',
  ],
  mspx: ['0.1.alpha', '0.27.683.1.alpha', '0.27.683.alpha'],
};
const SYSTEM = { espectrum: 'ZX Spectrum', cpcesp: 'Amstrad CPC', mspx: 'MSX' };
// releases published up to 1.0 need SPIFFS (checked with tools/check_firmware.py)
const incompatible = (key, v) => key === 'espectrum' && /^1\.0($|beta|rc)/.test(v);
// the computers each emulator emulates, as in main/catalog.cpp
const MODELS = {
  espectrum: '48K · 128K · +2 · +2A · +3 · Pentagon · TK90X · TK95 · ZX81 (ROM)',
  cpcesp: 'CPC 464 · 664 · 6128',
  mspx: 'MSX1 PAL · NTSC',
};
const LIST = Object.keys(SAMPLE).map(key => ({
  key,
  system: SYSTEM[key],
  versions: [...SAMPLE[key]].sort(newerFirst),
}));
// extra emulators of loader.ini, with the logos of tools/extra_logos.js (docs/en/extra-emulators.md)
const EXTRA = LIST.concat([
  {
    key: 'especcy',
    system: 'ZX Spectrum',
    models: '48K · 128K · +2A · Pentagon · TK90X · TK95 · ZX81 (ROM)',
    versions: ['2606232359', '2606232359.nopsram', '2606171645'],
  },
  { key: 'coco', system: 'Tandy CoCo', models: 'CoCo 2 · CoCo 3', versions: ['0.24.0', '0.23.0', '0.22.0'] },
  { key: 'appleii', system: 'Apple II', models: 'II · II+ · IIe', versions: ['0.10.0', '0.9.2', '0.9.1'] },
  { key: 'pcxt', system: 'IBM PC/XT', models: 'CGA · Hercules · EGA', versions: ['1.0'] },
  { key: 'macplus', system: 'Macintosh', models: '', versions: ['0.2.0', '0.1.0'] },
  { key: 'mc1000', system: 'CCE MC-1000', models: '', versions: ['0.0.9'] },
]);
const index = (n, v) => {
  const i = LIST[n].versions.indexOf(v);
  if (i < 0) throw new Error(v);
  return i;
};

// fingerprint marks of Ui::icon
// Ui::icon: fingerprint marks, and the origin of the image (8x8)
const ORIGIN_ART = {
  github: [0xc3, 0xc3, 0x42, 0x44, 0x48, 0x70, 0xc0, 0xc0],
  patreon: [0x9c, 0xbe, 0xbe, 0xbe, 0x9c, 0x80, 0x80, 0x80],
  web: [0x3c, 0x5a, 0x99, 0xff, 0x99, 0x5a, 0x3c, 0x00],
  private: [0x00, 0xff, 0xc3, 0xa5, 0x99, 0x81, 0xff, 0x00],
};
const ORIGIN_COLOR = { github: WHITE, patreon: [255, 85, 85], web: AMBER, private: [170, 255, 85] };
function icon(s, x, y, mark, c) {
  if (mark.startsWith('origin:')) {
    const k = mark.slice(7);
    for (let r = 0; r < 8; r++)
      for (let i = 0; i < 8; i++) {
        if ((ORIGIN_ART[k][r] >> (7 - i)) & 1) s.fill(x + i, y + r, 1, 1, ORIGIN_COLOR[k]);
      }
    return;
  }
  if (mark === 'ok' || mark === 'known')
    [
      [0, 4],
      [1, 5],
      [2, 6],
      [3, 5],
      [4, 4],
      [5, 3],
      [6, 2],
      [7, 1],
    ].forEach(([i, j]) => s.fill(x + i, y + j, 1, 2, c));
  else if (mark === 'bad')
    for (let i = 0; i < 7; i++) {
      s.fill(x + i, y + i, 2, 1, c);
      s.fill(x + 6 - i, y + i, 2, 1, c);
    }
  else for (let i = 0; i < 3; i++) s.fill(x + i * 3, y + 6, 1, 1, c);
}

function menu(
  s,
  {
    list = LIST,
    tick = 0,
    sel,
    ver,
    loaded,
    countdown,
    video = 'VGA 400x300 60Hz',
    board = 'TTGO VGA32',
    check,
    keyboard = false,
    membrane = false,
    btKeyboard = false,
    pads = 0,
    mouse = false,
    keys = 'kbd',
    filter,
    bt = 0,
    btConnected = 0,
    origin,
    upg,
    date,
    layout = 'list',
  },
) {
  header(s);
  if (!list.length) {
    // no images on the card (as Ui::menu): what to do where the cards go, and no version box
    s.centered(160, 92, s.tr('S_NO_BIN'), AMBER);
    s.centered(160, 112, s.tr('S_NO_BIN_HINT'), GREY, true);
    footer(s, {
      layout: 'A',
      keys,
      board,
      video,
      keyboard,
      membrane,
      btKeyboard,
      pads,
      mouse,
      bt,
      btConnected,
      filter,
      countdown,
    });
    return;
  }
  if (layout === 'cards') {
    s.centered(160, 40, s.tr('S_SELECT'), GREY);
    // a card per emulator with images, up to three centred, scrolling when there are more (as Ui::menu)
    const first = Math.max(0, Math.min(sel - 1, list.length - 3));
    const shown = Math.min(list.length, 3);
    const x0 = Math.floor((320 - (shown * 100 + (shown - 1) * 4)) / 2);
    list.slice(first, first + 3).forEach((e, i) => {
      const n = first + i,
        x = x0 + i * 104,
        on = n === sel,
        art = img(e.key),
        nv = e.versions.length;
      s.box(x, 66, 100, 80, on ? DARK : BLACK, on ? SELLINE : DIM, on ? 3 : 1);
      s.image(x + Math.floor((100 - art.w) / 2), 72 + Math.floor((32 - art.h) / 2), art);
      s.centered(x + 50, 110, e.system, on ? WHITE : GREY, true);
      // the selected card: the computers it emulates, scrolling from right to left
      if (on && (e.models || MODELS[e.key])) {
        const loop = (e.models || MODELS[e.key]) + ' · ',
          w = loop.length * 6,
          start = x + 96 - (tick % w);
        for (let k = -1; k <= 2; k++) s.clipped(start + k * w, 120, loop, CYAN, x + 4, x + 96);
      }
      s.centered(
        x + 50,
        132,
        s.tr(nv === 1 ? 'S_VERSIONS_ONE' : 'S_VERSIONS_MANY').replace('%d', nv),
        on ? CYAN : GREY,
        true,
      );
    });
    s.tri(1, 106, 0, first > 0 ? WHITE : BLACK);
    s.tri(318, 106, 1, first + 3 < list.length ? WHITE : BLACK);
    const e = list[sel];
    s.box(4, 151, 312, 34, BLACK, AMBER);
    if (e.versions.length > 1) {
      s.tri(14, 162, 2, AMBER);
      s.tri(14, 174, 3, AMBER);
    }
    // Ui::positionBar: where the version is among them
    if (e.versions.length > 1) {
      const thumb = Math.max(3, Math.floor(27 / e.versions.length)),
        top = 155 + Math.floor(((27 - thumb) * ver) / (e.versions.length - 1));
      s.fill(307, 155, 3, 27, DIM);
      s.fill(307, top, 3, thumb, AMBER);
    }
    // as Ui::menu: first line centred, the origin icon and the version with its date (yyyymmdd in the database)
    const CX = 160;
    const title = date
      ? `${e.versions[ver]} (${String(date).slice(6, 8)}-${String(date).slice(4, 6)}-${String(date).slice(0, 4)})`
      : e.versions[ver];
    const titleShown = title.slice(0, 34 - (origin ? 2 : 0));
    let x1 = 24 + Math.floor((Math.max(24, CX - (titleShown.length + (origin ? 2 : 0)) * 4) - 24) / 8) * 8;
    if (origin) {
      icon(s, x1, 158, 'origin:' + origin, WHITE);
      x1 += 16;
    }
    s.text(x1, 155, titleShown, WHITE);
    const v = e.versions[ver],
      bad = incompatible(e.key, v),
      isLoaded = loaded === `${e.key}-${v}`;
    const stageName = s.tr(
      ['S_STAGE_ALPHA', 'S_STAGE_BETA', 'S_STAGE_PRERELEASE', 'S_STAGE_RC', 'S_STAGE_RELEASE'][parseVersion(v).stage],
    );
    // second line, as Ui::menu: the position on the left; centred, kind, problem or (upg), loaded, mark
    const pos = `${ver + 1}/${e.versions.length}`;
    s.text(22, 171, pos, GREY, true);
    const pieces = [[stageName[0].toUpperCase() + stageName.slice(1), WHITE]];
    if (bad) pieces.push([s.tr('S_INCOMPATIBLE'), RED]);
    else if (upg) pieces.push(['(upg)', CYAN]);
    if (isLoaded) pieces.push([s.tr('S_LOADED'), GREEN]);
    if (check)
      pieces.push(['  ', check === 'ok' ? GREEN : check === 'known' ? AMBER : check === 'bad' ? RED : GREY, check]);
    const gap = (p, i) => (i === 0 ? 0 : p[2] ? 6 : 18);
    const width = pieces.reduce((n, p, i) => n + p[0].length * 6 + gap(p, i), 0);
    let x = Math.max(22 + pos.length * 6 + 12, CX - Math.floor(width / 2));
    x = 22 + Math.floor((x - 22 + 5) / 6) * 6;
    pieces.forEach(([t, c, mark], i) => {
      if (i && !mark) s.text(x, 171, ' - ', GREY, true);
      x += gap([t, c, mark], i);
      if (mark) icon(s, x + 2, 172, mark, c);
      else s.text(x, 171, t, c, true);
      x += t.length * 6;
    });
  } else {
    const e = list[sel];
    // as Ui::versionRow: name, origin, fingerprint mark, kind and date of one version
    const rowOf = (key, v, i) => {
      const st = parseVersion(v).stage;
      return {
        v,
        stage: st,
        origin: st === 4 ? 'github' : 'patreon',
        check: check || 'ok',
        // dates going back a few weeks a version, newest first (the database has the real ones)
        date: (() => {
          const d = new Date(Date.UTC(2026, 11, 11) - i * 17 * 86400000);
          return [d.getUTCDate(), d.getUTCMonth() + 1, d.getUTCFullYear() % 100]
            .map(n => String(n).padStart(2, '0'))
            .join('/');
        })(),
        loaded: loaded === `${key}-${v}`,
      };
    };
    const STAGE_SHORT = ['Alpha', 'Beta', 'Pre', 'RC', 'Release'];
    const versionRow = (x0, y, w, r, on) => {
      s.box(x0, y - 3, w, 15, on ? DARK : PANEL, on ? SELLINE : PANEL, on ? 1 : 0);
      const name = r.v.length > 10 ? r.v.slice(0, 9) + '~' : r.v;
      s.text(x0 + 6, y, name, on ? SELTEXT : r.loaded ? GREEN : GREY, true);
      icon(s, x0 + 70, y + 1, 'origin:' + r.origin);
      icon(
        s,
        x0 + 80,
        y + 1,
        r.check,
        r.check === 'ok' ? GREEN : r.check === 'known' ? AMBER : r.check === 'bad' ? RED : GREY,
      );
      s.text(x0 + 92, y, STAGE_SHORT[r.stage], on ? SELTEXT : r.stage === 4 ? LGREEN : PURE_AMBER, true);
      s.text(x0 + 142, y, r.date, on ? SELTEXT : GREY, true);
    };
    const v = e.versions[ver],
      bad = incompatible(e.key, v);
    let detail = `${ver + 1}/${e.versions.length}  ${v}`;
    if (bad) detail += ' · ' + s.tr('S_INCOMPATIBLE');
    else if (upg) detail += ' (upg)';
    if (loaded === `${e.key}-${v}`) detail += ' · ' + s.tr('S_LOADED');
    const centredIn = (x, chars, y, str, c) => {
      const t = str.slice(0, chars);
      s.text(x + Math.floor((chars - t.length) / 2) * 6, y, t, c, true);
    };
    if (layout === 'list') {
      // Ui::menuList: the emulators in a column, the versions of the selected one in a table
      const first = Math.max(0, Math.min(sel - 1, list.length - 3));
      list.slice(first, first + 3).forEach((em, i) => {
        const n = first + i,
          y = 28 + i * 48,
          on = n === sel,
          art = img(em.key),
          num = String(em.versions.length);
        s.box(4, y, 104, 46, on ? DARK : PANEL, on ? SELLINE : DIM, on ? 2 : 1);
        s.fill(8, y + 3, 96, 29, INK);
        s.image(8 + Math.floor((96 - art.w) / 2), y + 3 + Math.floor((29 - art.h) / 2), art);
        s.text(10, y + 34, em.system.slice(0, 15 - num.length), on ? SELTEXT : GREY, true);
        s.text(102 - num.length * 6, y + 34, num, on ? SELTEXT : CYAN, true);
      });
      if (sel > 0) s.tri(46, 178, 2, CYAN);
      if (sel + 1 < list.length) s.tri(66, 178, 3, CYAN);
      s.box(112, 28, 204, 142, PANEL, DIM);
      s.text(118, 32, s.tr('S_COL_VERSION'), CYAN, true);
      s.text(204, 32, s.tr('S_COL_TYPE'), CYAN, true);
      s.text(254, 32, s.tr('S_COL_DATE'), CYAN, true);
      s.fill(116, 43, 196, 1, DIM);
      const ROWS = 7,
        top = Math.max(0, Math.min(ver - 3, e.versions.length - ROWS));
      for (let r = 0; r < ROWS && top + r < e.versions.length; r++)
        versionRow(114, 50 + r * 16, 192, rowOf(e.key, e.versions[top + r], top + r), top + r === ver);
      if (e.versions.length > 1) {
        const H = 118,
          thumb = Math.min(H, Math.max(4, Math.floor((H * ROWS) / e.versions.length)));
        s.fill(310, 47, 2, H, DIM);
        s.fill(310, 47 + Math.floor(((H - thumb) * ver) / (e.versions.length - 1)), 2, thumb, CYAN);
      }
      centredIn(112, 34, 174, detail, WHITE);
    } else {
      // Ui::menuCarousel: one big card, the ones next to it at the edges, three versions under it
      if (sel > 0) s.box(-1, 36, 22, 76, PANEL, DIM);
      if (sel + 1 < list.length) s.box(299, 36, 22, 76, PANEL, DIM);
      if (sel > 0) s.tri(28, 74, 0, CYAN);
      if (sel + 1 < list.length) s.tri(291, 74, 1, CYAN);
      s.box(36, 28, 248, 92, DARK, SELLINE, 2);
      s.fill(110, 33, 100, 31, INK);
      const art = img(e.key);
      s.image(110 + Math.floor((100 - art.w) / 2), 33 + Math.floor((31 - art.h) / 2), art);
      s.centered(160, 67, e.system, SELTEXT);
      const models = e.models || MODELS[e.key] || '';
      if (models.length * 6 <= 240) s.centered(160, 86, models, SELTEXT, true);
      else s.clipped(40 - (tick % (models.length * 6)), 86, models + ' · ' + models, CYAN, 40, 280);
      const nv = e.versions.length;
      s.centered(160, 104, s.tr(nv === 1 ? 'S_VERSIONS_ONE' : 'S_VERSIONS_MANY').replace('%d', nv), SELTEXT, true);
      const dx = Math.min(8, Math.floor(240 / list.length)),
        x = 160 - Math.floor((list.length * dx) / 2);
      list.forEach((_, i) => s.fill(x + i * dx + 1, 123, dx - 3, 3, i === sel ? CYAN : DIM));
      for (let r = -1; r <= 1; r++) {
        const i = ver + r;
        if (i < 0 || i >= e.versions.length) continue;
        versionRow(64, 147 + r * 15, 192, rowOf(e.key, e.versions[i], i), r === 0);
      }
      centredIn(28, 44, 176, detail, WHITE);
    }
  }
  if (countdown) {
    const t = s.tr('S_BOOT_IN').replace('%d', countdown);
    s.text(314 - t.length * 6, 7, t, PURE_AMBER, true);
  }
  footer(s, {
    layout: 'A',
    keys,
    board,
    video,
    keyboard,
    membrane,
    btKeyboard,
    pads,
    mouse,
    bt,
    btConnected,
    filter,
  });
}
const panel = s => s.box(20, 70, 280, 110, PANEL, SELLINE, 2);
function ask(s, from) {
  panel(s);
  s.centered(160, 96, s.tr('S_COPY_Q').replace('%s', from.slice(0, 18)), WHITE, true);
  s.centered(160, 142, s.tr('S_YES_NO'), AMBER);
}
function keepMode(s) {
  panel(s);
  s.centered(160, 92, s.tr('S_KEEP_MODE'), WHITE);
  s.centered(160, 118, 'CRT 384x288 50Hz', CYAN);
  s.centered(160, 142, s.tr('S_YES_NO'), AMBER);
  s.centered(160, 163, '8 s', GREY, true);
}

// Ui::help: the sections as marks on the left, the one in use on the right (section 0 keys, 1 pads,
// 2 marks of the foot, 3 marks of the versions)
function help(s, section = 0) {
  const RX = 40,
    TOP = 28,
    TITLES = ['S_HS_KEYS', 'S_HS_PADS', 'S_HS_ICONS', 'S_HS_VERSIONS'];
  header(s, s.tr(TITLES[section]), WHITE);
  s.fill(36, 26, 1, 184, DIM);
  TITLES.forEach((_, i) => {
    const y = TOP + i * 30;
    s.box(4, y, 29, 26, i === section ? DARK : PANEL, i === section ? SELLINE : DIM);
    if (i === 0) kbdMark(s, 13, y + 9);
    else if (i === 1) megaDriveMark(s, 14, y + 10);
    else if (i === 2) {
      mouseMark(s, 10, y + 8, false);
      padMark(s, 21, y + 8);
    } else {
      icon(s, 9, y + 9, 'origin:github', WHITE);
      icon(s, 20, y + 9, 'ok', GREEN);
    }
  });
  const ARROWS = (x, y, a, b) => {
    s.tri(x + 4, y + 5, a, CYAN);
    s.tri(x + 16, y + 5, b, CYAN);
  };
  if (section === 0) {
    const keys = [
      '',
      '',
      'PgUp PgDn',
      'Home End',
      'ENTER',
      'DEL',
      'F',
      'Ctrl+Alt+Del',
      'V',
      'O',
      'C',
      'W',
      'B',
      '1-4+Q/W/E',
      'X',
      'PrtScr',
    ];
    const names = [
      'EMULATOR',
      'VERSION',
      'JUMP',
      'ENDS',
      'BOOT',
      'RESET',
      'FILTER',
      'RESTART',
      'VIDEO',
      'OPTIONS',
      'CREDITS',
      'WIFI',
      'BLUETOOTH',
      'BOOT_KEYS',
      'STATS',
      'CAPTURE',
    ];
    keys.forEach((k, i) => {
      const y = TOP + 2 + i * 11;
      if (i < 2) ARROWS(RX, y, i === 0 ? 0 : 2, i === 0 ? 1 : 3);
      else s.text(RX, y, k, CYAN, true);
      s.text(RX + 78, y, s.tr(`S_H_${names[i]}`), i % 2 ? GREY : WHITE, true);
    });
  } else if (section === 1) {
    const COL = [186, 230, 274];
    megaDriveMark(s, COL[0] + 8, TOP + 3);
    padMark(s, COL[1] + 10, TOP + 1);
    btPadMark(s, COL[2] + 8, TOP + 3);
    s.fill(RX, TOP + 13, 316 - RX, 1, DIM);
    // as main/pad.cpp: Mega Drive pad, Atari joystick, Bluetooth pad ('<>' and '^v': the arrows)
    const rows = [
      ['S_H_EMULATOR', '<>', '<>', '<>'],
      ['S_H_VERSION', '^v', '^v', '^v'],
      ['S_H_BOOT', 'A', '1', 'A'],
      ['S_H_VIDEO', 'B', '2+v', 'B'],
      ['S_H_OPTIONS', 'START', '2', 'START'],
      ['S_H_WIFI', 'MODE', '2+^', 'SELECT'],
      ['S_H_BLUETOOTH', 'Y', '2+>', 'Y'],
      ['S_H_FILTER', 'Z', '2+<', 'X'],
      ['S_H_CAPTURE', 'C', '2+1', 'CAPTURE'],
      ['S_HP_ACCEPT', 'A', '1', 'A'],
      ['S_HP_BACK', 'B', '2', 'B'],
    ];
    const DIR = { '^': 2, v: 3, '<': 0, '>': 1 };
    rows.forEach(([label, ...names], r) => {
      const y = TOP + 18 + r * 15;
      let l = s.tr(label);
      if (l.length > 23) l = l.slice(0, 22) + '~';
      s.text(RX, y, l, WHITE, true);
      names.forEach((n, k) => {
        const x = COL[k] + 20 - n.length * 3;
        [...n].forEach((c, i) => {
          if (c in DIR) {
            const cx = x + i * 6 + 2,
              cy = y + 4,
              d = DIR[c];
            for (let q = 0; q < 3; q++) {
              if (d === 2) s.fill(cx - q, cy - 1 + q, 2 * q + 1, 1, PURE_AMBER);
              if (d === 3) s.fill(cx - q, cy + 1 - q, 2 * q + 1, 1, PURE_AMBER);
              if (d === 0) s.fill(cx - 1 + q, cy - q, 1, 2 * q + 1, PURE_AMBER);
              if (d === 1) s.fill(cx + 1 - q, cy - q, 1, 2 * q + 1, PURE_AMBER);
            }
          } else s.text(x + i * 6, y, c, PURE_AMBER, true);
        });
      });
    });
  } else if (section === 2) {
    let y = TOP + 2;
    const row = k => {
      s.text(RX + 30, y + 1, s.tr(k), WHITE, true);
      y += 16;
    };
    (kbdMark(s, RX + 6, y + 2, 'ps2'), row('S_HI_PS2'));
    (kbdMark(s, RX + 6, y + 2, 'zx'), row('S_HI_MEMBRANE'));
    (kbdMark(s, RX + 6, y + 2, 'bt'), row('S_HI_BTKEYB'));
    (mouseMark(s, RX + 8, y, false), row('S_HI_MOUSE'));
    (mouseMark(s, RX + 8, y, true), row('S_HI_BTMOUSE'));
    (padMark(s, RX + 8, y), row('S_HI_ATARI'));
    (megaDriveMark(s, RX + 6, y + 1), row('S_HI_MEGADRIVE'));
    (btPadMark(s, RX + 6, y + 1), row('S_HI_BTPAD'));
    (btRune(s, RX + 8, y, GREY), row('S_HI_BT'));
    (btRune(s, RX + 4, y, CYAN), s.text(RX + 13, y, '2', CYAN, true), row('S_HI_BTCONN'));
    (battery(s, RX + 6, y + 2, 60), row('S_HI_BATTERY'));
  } else {
    let y = TOP + 2;
    const row = k => {
      s.text(RX + 30, y, s.tr(k), WHITE, true);
      y += 16;
    };
    ['github', 'patreon', 'web', 'private'].forEach((o, i) => {
      icon(s, RX + 8, y + 1, 'origin:' + o, WHITE);
      row(['S_HV_GITHUB', 'S_HV_PATREON', 'S_HV_WEB', 'S_HV_PRIVATE'][i]);
    });
    (icon(s, RX + 8, y + 1, 'ok', GREEN), row('S_HV_OFFICIAL'));
    (icon(s, RX + 8, y + 1, 'known', AMBER), row('S_HV_KNOWN'));
    (icon(s, RX + 8, y + 1, 'bad', RED), row('S_HV_UNKNOWN'));
    (icon(s, RX + 8, y + 1, 'pending', GREY), row('S_HV_PENDING'));
    (s.text(RX, y, '1.5', GREEN, true), row('S_HV_LOADED'));
    s.text(RX + 30, y, 'Release', LGREEN, true);
    s.text(RX + 78, y, 'RC Pre Beta Alpha', PURE_AMBER, true);
    s.text(RX + 30, y + 12, s.tr('S_HV_KINDS'), WHITE, true);
  }
  s.fill(0, 214, 320, 26, BAR);
  s.fill(0, 214, 320, 1, BARLINE);
  s.text(4, 222, s.tr('S_HELP_NAV'), GREY, true);
  versionLabel(s);
}

function scan(s) {
  s.fill(0, 0, 320, 240, BLACK);
  s.box(0, 0, 320, 240, BLACK, WHITE, 2);
  header(s);
  s.centered(160, 62, s.tr('S_SCAN_TITLE'), GREY, true);
  s.centered(160, 100, 'VGA 720x576 50Hz', CYAN);
  s.centered(160, 120, '4+W', GREY, true);
  const t = s.tr('S_SCAN_PRESS');
  s.centered(160, 150, t, YELLOW, t.length > 33);
  s.centered(160, 186, s.tr('S_SCAN_NEXT').replace('%d', 2), GREY, true);
}

const versionLabel = s => {
  const v = 'v' + VERSION;
  s.text(318 - v.length * 6, 229, v, GREY, true);
};
const checkbox = (s, x, y, on) => {
  s.box(x, y, 10, 10, BLACK, WHITE);
  if (on) s.fill(x + 2, y + 2, 6, 6, GREEN);
};

// Ui::options: the sections on the left, the options of the one in use on the right, and what the
// selected one does under them. sel: the line, in the order of the firmware
const OPTIONS = [
  [0, 'lang', 'S_OPT_LANGUAGE'],
  [0, 'value', 'S_OPT_AUTOBOOT', s => '3 s'],
  [0, 'check', 'S_SHORT_LOG', false, 'S_OPT_LOG'],
  [0, 'link', 'S_OPT_HELP_LINK', null, 'S_HELP_HELP_LINK'],
  [1, 'value', 'S_OPT_THEME', s => s.tr('S_THEME_GRAFITO'), 'S_HELP_THEME'],
  [1, 'value', 'S_OPT_MENU', s => s.tr('S_MENU_LIST'), 'S_HELP_MENU'],
  [1, 'value', 'S_OPT_SAVER', s => s.tr('S_MINUTES').replace('%d', 5)],
  [2, 'value', 'S_SHORT_SCAN', s => '3 s', 'S_OPT_SCAN'],
  [2, 'check', 'S_SHORT_SYNC', true, 'S_OPT_SYNC'],
  [2, 'check', 'S_SHORT_CSYNC', false, 'S_OPT_CSYNC'],
  [2, 'center', 'S_SHORT_CENTER_X', s => '+0', 'S_OPT_CENTER_X'],
  [2, 'center', 'S_SHORT_CENTER_Y', s => '+0', 'S_OPT_CENTER_Y'],
  [3, 'check', 'S_SHORT_VERIFY', true, 'S_OPT_VERIFY'],
  [3, 'check', 'S_SHORT_JOYSYNC', true, 'S_OPT_JOYSYNC'],
  [3, 'check', 'S_SHORT_RSTOFF', false, 'S_OPT_RSTOFF'],
  [3, 'check', 'S_SHORT_BOARD_SYNC', true, 'S_HELP_BOARD_SYNC'],
  [3, 'check', 'S_SHORT_STARTMSG', true, 'S_OPT_STARTMSG'],
  [4, 'link', 'S_H_BLUETOOTH'],
  [5, 'check', 'S_SHORT_LOADER_OFFER', true, 'S_OPT_LOADER_OFFER'],
  [5, 'check', 'S_SHORT_UPDATE_CHECK', false, 'S_OPT_UPDATE_CHECK'],
  [5, 'check', 'S_SHORT_DB_UPDATE', true, 'S_OPT_DB_UPDATE'],
  [5, 'check', 'S_SHORT_PRERELEASES', false, 'S_OPT_PRERELEASES'],
];
const SECTIONS = ['S_SEC_GENERAL', 'S_SEC_LOOK', 'S_SEC_VIDEO', 'S_SEC_EMULATORS', 'S_SEC_BLUETOOTH', 'S_SEC_UPDATES'];
function options(s, sel, crt = false) {
  const NAMES = { en: 'English', es: 'Español', pt: 'Português', it: 'Italiano', fr: 'Français' };
  const TOP = 30,
    STEP = 18,
    RX = 106,
    section = OPTIONS[sel][0];
  s.fill(0, 0, 320, 240, BLACK);
  header(s, s.tr('S_OPTIONS'), WHITE);
  s.fill(101, 26, 1, 184, DIM);
  SECTIONS.forEach((name, i) => {
    const y = TOP + i * STEP,
      on = i === section;
    if (on) s.box(4, y - 4, 94, 17, DARK, SELLINE);
    s.text(9, y + 1, s.tr(name), on ? SELTEXT : GREY, true);
  });
  OPTIONS.filter(l => l[0] === section).forEach(([, kind, label, value], n) => {
    const y = TOP + n * STEP,
      i = OPTIONS.findIndex(l => l[2] === label),
      on = i === sel,
      usable = crt || kind !== 'center',
      fg = on ? SELTEXT : usable ? WHITE : DIM;
    if (on) s.box(RX - 4, y - 4, 320 - RX, 17, DARK, SELLINE);
    if (kind === 'check') {
      checkbox(s, RX, y, value);
      s.text(RX + 16, y + 1, s.tr(label), value ? fg : on ? SELTEXT : GREY, true);
      return;
    }
    if (kind === 'link') {
      s.text(RX, y + 1, s.tr(label), fg, true);
      s.tri(306, y + 5, 1, on ? SELTEXT : CYAN);
      return;
    }
    let lx = RX,
      v;
    if (kind === 'lang') {
      s.image(RX, y - 2, img(`flag_${s.lang}`));
      lx += 26;
      v = NAMES[s.lang];
    } else v = value(s);
    s.text(lx, y + 1, s.tr(label), fg, true);
    v = `< ${v} >`;
    s.text(312 - v.length * 6, y + 1, v, on ? SELTEXT : usable ? CYAN : DIM, true);
  });
  // what the selected option does: up to four lines of 34 characters
  s.box(RX - 4, 146, 320 - RX - 2, 62, PANEL, DIM);
  let all = s.tr(OPTIONS[sel][4] || OPTIONS[sel][2]),
    y = 151;
  while (all && y < 200) {
    let n = all.length <= 34 ? all.length : all.lastIndexOf(' ', 34);
    if (n <= 0) n = Math.min(34, all.length);
    s.text(RX + 2, y, all.slice(0, n), GREY, true);
    all = all.slice(n).trimStart();
    y += 12;
  }
  s.fill(0, 214, 320, 26, BAR);
  s.fill(0, 214, 320, 1, BARLINE);
  s.text(4, 222, s.tr('S_OPT_HELP'), GREY, true);
}

// The language of the first start, after the video mode, as Ui::firstLanguage (the texts follow the
// flag chosen; left: seconds before the one chosen is kept)
function bigImage(s, x, y, m, k) {
  for (let j = 0; j < m.h; j++)
    for (let i = 0; i < m.w; i++) {
      const p = m.data[j * m.w + i];
      if (p >> 6) s.fill(x + i * k, y + j * k, k, k, [(p & 3) * 85, ((p >> 2) & 3) * 85, ((p >> 4) & 3) * 85]);
    }
}
function firstLanguage(s, sel, left) {
  const CODES = ['en', 'es', 'pt', 'it', 'fr'];
  const NAMES = ['English', 'Español', 'Português', 'Italiano', 'Français'];
  const [title, help, count] = ['S_FIRST_LANG_TITLE', 'S_FIRST_LANG_HELP', 'S_FIRST_LANG_LEFT'].map(k => s.tr(k));
  s.fill(0, 0, 320, 240, BLACK);
  header(s, title, WHITE);
  // the flag chosen, big, in its pixels as an 8-bit game would draw it
  bigImage(s, 160 - 42, 34, img(`flag_${CODES[sel]}`), 4);
  s.centered(160, 98, NAMES[sel], WHITE);
  // all of them, the one chosen in a frame
  CODES.forEach((c, i) => {
    const x = 22 + i * 58;
    if (i === sel) s.box(x - 4, 124, 50, 36, DARK, CYAN, 2);
    bigImage(s, x, 128, img(`flag_${c}`), 2);
  });
  s.centered(160, 176, help, GREY, true);
  // the time left, as a bar that empties
  const w = Math.round((200 * left) / 10);
  s.box(60, 196, 200, 6, BLACK, DIM, 1);
  s.fill(60, 196, w, 6, AMBER);
  s.centered(160, 208, count.replace('%d', left), AMBER, true);
  versionLabel(s);
}

// Bluetooth controllers (B), as Ui::bluetooth. pads: [name, seat (-1 not connected, 2 keyboard),
// keyboard, battery or -1]; left: seconds of pairing
function bluetooth(s, { on = true, share = true, pads = [], sel = 0, left = 0, state } = {}) {
  s.fill(0, 0, 320, 240, BLACK);
  header(s, s.tr('S_H_BLUETOOTH'), WHITE);
  s.text(26, 92, s.tr('S_BT_PAIRED'), CYAN, true);
  if (!pads.length) s.text(44, 113, s.tr('S_BT_NONE'), GREY, true);
  const rowY = i => (i < 3 ? 34 + i * 16 : 112 + (i - 3) * 16),
    usable = on;
  for (let i = 0; i < 3 + pads.length; i++) {
    const y = rowY(i);
    if (i === sel) s.box(12, y - 4, 296, 16, DARK, CYAN);
    if (i === 0) {
      checkbox(s, 26, y, usable);
      s.text(44, y + 1, 'Bluetooth', usable ? WHITE : GREY, true);
    } else if (i === 1) {
      checkbox(s, 26, y, usable && share);
      s.text(44, y + 1, s.tr('S_BT_SHARE'), usable && share ? WHITE : GREY, true);
    } else if (i === 2) {
      s.text(44, y + 1, s.tr('S_BT_PAIR'), usable && !state ? WHITE : GREY, true);
      if (left) s.text(300 - `${left} s`.length * 6, y + 1, `${left} s`, AMBER, true);
    } else {
      const [name, seat, kbd, bat] = pads[i - 3],
        live = seat >= 0;
      if (kbd) kbdMark(s, 26, y + 1, 'bt');
      else btPadMark(s, 27, y + 1);
      s.text(44, y + 1, name, live ? WHITE : GREY, true);
      const t = !live
        ? s.tr('S_BT_NOT_CONNECTED')
        : seat === 2
          ? s.tr('S_BT_CONNECTED')
          : `${s.tr('S_BT_CONNECTED')} (${seat + 1})`;
      let tx = 300 - t.length * 6;
      if (live && bat >= 0) {
        tx -= 16;
        battery(s, 289, y + 1, bat);
      }
      s.text(tx, y + 1, t, live ? GREEN : GREY, true);
    }
  }
  if (state) s.centered(160, 190, s.tr(state), state === 'S_BT_FAILED' ? RED : AMBER, true);
  else if (left) s.centered(160, 190, s.tr('S_BT_PAIR_HINT'), AMBER, true);
  s.centered(160, 212, s.tr(sel >= 3 ? 'S_BT_HELP_FORGET' : 'S_BT_HELP'), GREY, true);
  versionLabel(s);
}

// list of video modes (V), as Ui::chooseVideo
function videoModes(s, sel, current, sync) {
  const MODES = [
    ['1+Q', 'VGA 384x288 60Hz'],
    ['2+Q', 'VGA 400x300 60Hz'],
    ['3+Q', 'VGA 720x288 60Hz'],
    ['1+W', 'VGA 384x288 50Hz'],
    ['2+W', 'VGA 400x300 50Hz'],
    ['3+W', 'VGA 720x288 50Hz'],
    ['1+E 2+E', 'CRT 384x288 50Hz'],
    ['3+E', 'CRT 768x288 50Hz'],
    ['4+W', 'VGA 720x576 50Hz'],
  ];
  s.fill(0, 0, 320, 240, BLACK);
  header(s, s.tr('S_VIDEO_TITLE'), WHITE);
  MODES.forEach(([keys, name], i) => {
    const y = 36 + i * 15;
    if (i === sel) s.box(24, y - 2, 272, 14, DARK, CYAN);
    s.text(36, y, keys, i === sel ? CYAN : GREY, true);
    s.text(96, y, name, i === current ? GREEN : WHITE, true);
  });
  checkbox(s, 30, 178, sync);
  s.text(48, 179, s.tr('S_VIDEO_SYNC'), sync ? WHITE : GREY, true);
  s.centered(160, 198, s.tr('S_VIDEO_HELP'), GREY, true);
  s.centered(160, 212, s.tr('S_VIDEO_BOOTKEYS'), GREY, true);
  versionLabel(s);
}

// Screen::foot: Spectrum stripe, marks of keyboard and joysticks, board and version; video mode and site
// Screen::bluetoothMark, Screen::batteryMark, Screen::padMark, Screen::keyboardMark
function btRune(s, x, y, c) {
  [0x08, 0x0c, 0x2a, 0x1c, 0x08, 0x1c, 0x2a, 0x0c, 0x08].forEach((r, j) => {
    for (let i = 0; i < 7; i++) if ((r >> (6 - i)) & 1) s.fill(x + i, y + j, 1, 1, c);
  });
}
function battery(s, x, y, percent) {
  const c = percent <= 20 ? RED : percent <= 40 ? AMBER : GREEN;
  s.box(x, y, 10, 6, BLACK, GREY);
  s.fill(x + 10, y + 2, 1, 2, GREY);
  const w = Math.floor((percent * 8 + 50) / 100);
  if (w > 0) s.fill(x + 1, y + 1, w, 4, c);
}
function padMark(s, x, y) {
  s.fill(x + 2, y, 3, 2, CYAN);
  s.fill(x + 3, y + 2, 1, 4, GREY);
  s.fill(x, y + 6, 7, 3, CYAN);
  s.fill(x + 5, y + 5, 1, 1, RED);
}
// Screen::megaDriveMark, btPadMark, mouseMark
function megaDriveMark(s, x, y) {
  s.box(x, y, 10, 7, BLACK, CYAN);
  for (const c of [0, 9]) for (const r of [0, 6]) s.fill(x + c, y + r, 1, 1, BLACK);
  s.fill(x + 2, y + 3, 3, 1, WHITE);
  s.fill(x + 3, y + 2, 1, 3, WHITE);
  for (let b = 0; b < 3; b++) s.fill(x + 5 + b, y + 4 - (b === 1 ? 1 : 0), 1, 1, RED);
}
function btPadMark(s, x, y) {
  const blue = [85, 170, 255];
  s.box(x, y, 10, 5, BLACK, blue);
  s.fill(x, y + 5, 3, 2, blue);
  s.fill(x + 7, y + 5, 3, 2, blue);
  s.fill(x + 2, y + 2, 2, 1, WHITE);
  s.fill(x + 6, y + 1, 1, 1, WHITE);
  s.fill(x + 7, y + 2, 1, 1, WHITE);
}
function mouseMark(s, x, y, bluetooth) {
  const frame = bluetooth ? [85, 170, 255] : CYAN;
  s.box(x, y, 7, 9, BLACK, frame);
  for (const c of [0, 6]) for (const r of [0, 8]) s.fill(x + c, y + r, 1, 1, BLACK);
  s.fill(x + 3, y + 1, 1, 3, frame);
  s.fill(x + 1, y + 4, 5, 1, frame);
  s.fill(x + 3, y + 2, 1, 1, WHITE);
}
// Screen::keyboardMark: 'ps2' cyan, 'zx' the membrane (grey, rainbow), 'bt' Bluetooth (blue)
function kbdMark(s, x, y, kind = 'ps2') {
  const frame = kind === 'zx' ? GREY : kind === 'bt' ? [85, 170, 255] : CYAN;
  const keys = kind === 'ps2' ? GREY : WHITE;
  s.box(x, y, 12, 7, BLACK, frame);
  for (let r = 0; r < 2; r++) for (let k = 0; k < 4; k++) s.fill(x + 2 + k * 2 + r, y + 2 + r * 2, 1, 1, keys);
  if (kind === 'zx') {
    [RED, YELLOW, GREEN, CYAN].forEach((c, i) => s.fill(x + 7 + i, y + 5 - (i >= 2 ? 1 : 0), 1, 1, c));
    s.fill(x + 2, y + 5, 4, 1, keys);
  } else s.fill(x + 3, y + 5, 6, 1, keys);
}

// Screen::statsPanel: the diagnosis panel (X), small font, top right corner, over whatever screen is
// shown. rows: [label, value, colour]
function statsPanel(s, rows) {
  const w = 158,
    h = rows.length * 10 + 5,
    x = 320 - w - 2,
    y = 12;
  s.box(x, y, w, h, BLACK, AMBER);
  rows.forEach(([label, value, color], i) => {
    s.text(x + 4, y + 3 + i * 10, label, GREY, true);
    s.text(x + 4 + 4 * 6, y + 3 + i * 10, value, color || WHITE, true);
  });
}

// bt: 0 none, 1 on, 2 pairing; btConnected: devices connected
function foot(
  s,
  {
    board = 'TTGO VGA32',
    video = 'VGA 400x300 60Hz',
    keyboard = false,
    membrane = false,
    btKeyboard = false,
    pads = 0,
    mouse = false,
    bt = 0,
    btConnected = 0,
  } = {},
) {
  // pads: a number of joysticks (Atari type), or what each one is: 'atari', 'md' or 'bt'
  const types = Array.isArray(pads) ? pads : Array(pads).fill('atari');
  s.fill(0, 214, 320, 26, BAR);
  s.fill(0, 214, 320, 1, BARLINE);
  // foot (Screen::foot): the board and the video mode on the left; on the right, against the edge,
  // the marks (keyboards: membrane, PS/2, Bluetooth; joysticks; Bluetooth) and the version under them
  s.text(2, 220, board, WHITE, true);
  s.text(2, 230, video, GREY, true);
  const kbs = [
    [membrane, 'zx'],
    [keyboard, 'ps2'],
    [btKeyboard, 'bt'],
  ].filter(([on]) => on);
  const count = btConnected ? String(btConnected) : '';
  const width =
    kbs.length * 14 +
    (mouse ? 10 : 0) +
    types.reduce((w, k) => w + (k === 'atari' ? 10 : 13), 0) +
    (bt ? 7 + (count ? 2 + count.length * 6 : 0) : 0);
  let mx = 318 - width + (bt ? 0 : 2);
  for (const [, kind] of kbs) {
    kbdMark(s, mx, 221, kind);
    mx += 14;
  }
  if (mouse) {
    mouseMark(s, mx, 220, false);
    mx += 10;
  }
  for (const k of types) {
    if (k === 'md') megaDriveMark(s, mx, 221);
    else if (k === 'bt') btPadMark(s, mx, 221);
    else padMark(s, mx, 220);
    mx += k === 'atari' ? 10 : 13;
  }
  if (bt) {
    const c = bt === 2 ? AMBER : btConnected ? CYAN : GREY;
    btRune(s, mx, 219, c);
    if (count) s.text(mx + 9, 220, count, c, true);
  }
  const version = 'v' + VERSION;
  s.text(318 - version.length * 6, 230, version, GREY, true);
}

// WiFi mode, mirrors main/net/netui.cpp
function netFrame(s) {
  header(s);
  s.centered(160, 48, s.tr('N_TITLE'), AMBER);
  foot(s, { keyboard: true });
}
// NetUi::searching: the steps of a search on GitHub
// NetUi::searching: one line a group (emulator, loader, database, clock), its sources as tags, and
// how far it is. groups: [title, state ('done', 'work', 'wait', 'fail'), text, sources [[name, state]]]
function stateMark(s, x, y, st) {
  if (st === 'done') icon(s, x, y, 'ok', GREEN);
  else if (st === 'work') {
    s.fill(x, y + 3, 2, 2, PURE_AMBER);
    s.fill(x + 3, y + 3, 2, 2, PURE_AMBER);
    s.fill(x + 6, y + 3, 2, 2, DIM);
  } else if (st === 'fail') icon(s, x, y, 'bad', RED);
  else {
    s.box(x, y, 8, 8, PANEL, DIM);
    s.fill(x + 3, y + 2, 1, 3, DIM);
    s.fill(x + 4, y + 4, 2, 1, DIM);
  }
}
function searching(s, groups) {
  header(s, s.tr('N_SEARCHING'), WHITE);
  foot(s, { keyboard: true });
  const ended = groups.filter(g => g[1] === 'done' || g[1] === 'fail').length;
  s.text(8, 30, s.tr('N_SCAN_OF').replace('%d', ended).replace('%d', groups.length), WHITE, true);
  s.box(120, 29, 192, 10, PANEL, DIM);
  s.fill(122, 31, Math.floor((188 * ended) / groups.length), 6, CYAN);
  s.box(4, 44, 312, 164, PANEL, DIM);
  groups.slice(0, 7).forEach(([title, st, text, sources = []], i) => {
    const y = 51 + i * 22,
      on = st === 'work';
    if (on) s.box(6, y - 4, 300, 20, DARK, SELLINE);
    stateMark(s, 12, y + 2, st);
    s.text(26, y, title, on ? SELTEXT : st === 'wait' ? GREY : WHITE);
    let x = 26 + title.length * 8 + 8;
    sources.forEach(([name, ss]) => {
      const w = name.length * 6 + 5;
      s.box(
        x,
        y + 1,
        w,
        11,
        ss === 'done' ? [0, 85, 0] : ss === 'work' ? [85, 85, 0] : ss === 'fail' ? [85, 0, 0] : PANEL,
        DIM,
      );
      s.text(x + 3, y + 2, name, on ? SELTEXT : GREY, true);
      x += w + 3;
    });
    s.text(
      300 - text.length * 6,
      y + 2,
      text,
      st === 'done' ? GREEN : st === 'work' ? YELLOW : st === 'fail' ? RED : GREY,
      true,
    );
  });
  if (groups.length > 7) {
    const h = 154,
      t = Math.max(8, Math.floor((h * 7) / groups.length));
    s.fill(310, 47, 2, h, DIM);
    s.fill(310, 47, 2, t, CYAN);
  }
}
// NetUi::searchSummary: what each one found, ENTER for the versions
function searchSummary(s, groups) {
  header(s, s.tr('N_SEARCHING'), WHITE);
  foot(s, { keyboard: true });
  s.fill(0, 215, 200, 25, BAR);
  s.text(4, 222, s.tr('N_SUM_KEYS'), GREY, true);
  s.centered(160, 28, s.tr('N_SUM_TITLE'), GREEN);
  s.box(4, 46, 312, 164, PANEL, DIM);
  groups.slice(0, 8).forEach(([title, st, what], i) => {
    const y = 52 + i * 20;
    stateMark(s, 12, y + 2, st);
    s.text(26, y, title, WHITE);
    const c = st === 'fail' ? RED : /^[1-9]/.test(what) ? GREEN : GREY;
    s.text(306 - what.length * 6, y + 2, what, c, true);
    s.fill(10, y + 16, 298, 1, DIM);
  });
}

// a download from the versions screen: NetUi::message, then NetUi::transfer
function download(s, name, percent, line) {
  netFrame(s);
  s.centered(160, 110, s.tr('N_DOWNLOADING').replace('%s', name), WHITE);
  s.box(40, 140, 240, 12, PANEL, DIM);
  s.fill(42, 142, Math.floor((236 * percent) / 100), 8, CYAN);
  s.centered(160, 158, line, GREY);
}

// NetUi::qr: the modules of a QR code from tools/qr_preview.c (built once, with main/net/qrcodegen.c)
let qrTool;
function qrModules(text) {
  const { execFileSync } = require('child_process');
  if (!qrTool) {
    qrTool = path.join(ROOT, 'out', 'qr_preview');
    const zig = path.join(ROOT, '.tools/host/bin/python');
    const cc = fs.existsSync(zig) ? [zig, '-m', 'ziglang', 'cc'] : ['cc'];
    execFileSync(
      cc[0],
      [...cc.slice(1), '-O2', '-Imain/net', 'tools/qr_preview.c', 'main/net/qrcodegen.c', '-o', qrTool],
      {
        cwd: ROOT,
      },
    );
  }
  return execFileSync(qrTool, [text]).toString().trim().split('\n');
}
function qr(s, text) {
  const rows = qrModules(text),
    n = rows.length,
    scale = Math.max(1, Math.floor(108 / (n + 2))),
    size = (n + 2) * scale,
    x0 = 8 + Math.floor((120 - size) / 2),
    y0 = 30 + Math.floor((112 - size) / 2);
  s.fill(x0, y0, size, size, PURE_WHITE);
  rows.forEach((r, y) =>
    [...r].forEach((c, x) => c === '#' && s.fill(x0 + (x + 1) * scale, y0 + (y + 1) * scale, scale, scale, INK)),
  );
}
// NetUi::status: a QR code on the left, the network and the addresses on the right, what is going on below
function wifi(s, { ssid, ip, host = 'esp32loader', receiving, percent, events = [], pad, ap }) {
  s.fill(0, 0, 320, 240, BLACK);
  header(s, s.tr('N_TITLE'), WHITE);
  foot(s, { keyboard: true });
  // with a pad ('pad' DB9, 'bt' Bluetooth): its buttons on this screen (main/pad.cpp)
  // keyNames (main/layout.cpp): the keys named as the buttons of this screen
  const help = pad
    ? s
        .tr('N_HELP')
        .replace(/^N /, (pad === 'bt' ? 'SELECT' : 'MODE') + ' ')
        .replace(/ U /, ' A ')
        .replace(/ ESC /, ' B ')
    : s.tr('N_HELP');
  s.centered(160, 203, help, GREY, true);
  const right = (y, t, c) => s.text(140, y, t.length > 29 ? t.slice(0, 28) + '~' : t, c, true);
  if (ap) {
    qr(s, `WIFI:T:WPA;S:${ap.ssid};P:${ap.password};;`);
    right(36, s.tr('N_OWN_NETWORK').replace('%s', ap.ssid), WHITE);
    right(48, s.tr('N_PASSWORD').replace('%s', ap.password), YELLOW);
  } else {
    qr(s, `http://${ip}/`);
    right(36, s.tr('N_CONNECTED').replace('%s', ssid), GREEN);
  }
  right(72, s.tr('N_OPEN_BROWSER'), GREY);
  right(86, `${host}.local`, CYAN);
  right(98, ip, WHITE);
  if (receiving) {
    s.centered(160, 150, s.tr('N_RECEIVING').replace('%s', receiving), WHITE, true);
    s.box(40, 163, 240, 8, PANEL, DIM);
    s.fill(42, 165, Math.floor((236 * percent) / 100), 4, CYAN);
  }
  events.slice(-3).forEach(([what, name], i, a) => {
    const c = what === 'N_REJECTED' ? RED : i === a.length - 1 ? GREEN : GREY;
    s.centered(160, 172 + (i + 3 - a.length) * 10, s.tr(what).replace('%s', name), c, true);
  });
}
function networks(s, list, sel, current) {
  s.fill(0, 0, 320, 240, BLACK);
  header(s, s.tr('N_NETWORKS'), WHITE);
  const rows = [...list, [s.tr('N_HIDDEN')], [s.tr('N_ACCESS_POINT')]];
  rows.forEach(([name, rssi, open], i) => {
    const y = 46 + i * 16,
      on = i === sel;
    if (on) s.box(12, y - 3, 296, 15, DARK, CYAN);
    if (i >= list.length) {
      s.text(24, y, name, CYAN, true);
      return;
    }
    s.text(24, y, name, name === current ? GREEN : on ? WHITE : GREY, true);
    const bars = rssi > -55 ? 4 : rssi > -65 ? 3 : rssi > -75 ? 2 : 1;
    for (let b = 0; b < 4; b++) s.fill(268 + b * 5, y + 8 - b * 2, 3, 2 + b * 2, b < bars ? WHITE : DIM);
    if (!open) {
      s.fill(254, y + 3, 7, 6, AMBER);
      s.box(255, y, 5, 4, on ? DARK : BLACK, AMBER);
    }
  });
  s.centered(160, 204, s.tr('N_LIST_HELP'), GREY, true);
  foot(s, { keyboard: true });
}

// NetUi::input: a line of text and the keyboard on the screen under it (osk.h, NetUi::drawOsk)
const OSK_PAGES = [
  ['1234567890', 'qwertyuiop', 'asdfghjkl-', 'zxcvbnm._@'],
  ['1234567890', 'QWERTYUIOP', 'ASDFGHJKL-', 'ZXCVBNM._@'],
  ['!"#$%&\'()*', '+,/:;<=>?[', '\\]^`{|}~-_', '1234567890'],
];
function textInput(s, { title, value, secret = false, shown = !secret, page = 0, row = 0, col = 0, pad = true }) {
  s.fill(0, 0, 320, 240, BLACK);
  header(s, title, WHITE);
  const v = shown ? value : '*'.repeat(value.length);
  s.box(10, 26, 300, 22, BLACK, CYAN, 2);
  s.text(16, 31, v.slice(-35) + '_', WHITE);
  const X = 20,
    Y = 56,
    W = 28,
    H = 20;
  for (let r = 0; r < 4; r++)
    for (let c = 0; c < 10; c++) {
      const x = X + c * W,
        y = Y + r * H,
        on = row === r && col === c;
      s.box(x, y, W - 2, H - 2, on ? DARK : BLACK, on ? CYAN : DIM);
      s.text(x + (W - 2 - 8) / 2, y + 3, OSK_PAGES[page][r][c], on ? WHITE : GREY);
    }
  const first = [0, 2, 4, 6, 7, 8, 9, 10],
    labels = [
      page === 1 ? 'abc' : 'ABC',
      page === 2 ? 'abc' : '#+=',
      s.tr('N_OSK_SPACE'),
      '<-',
      shown ? '***' : 'abc',
      'ESC',
      'OK',
    ];
  labels.forEach((label, key) => {
    const x = X + first[key] * W,
      w = (first[key + 1] - first[key]) * W - 2,
      on = row === 4 && col === key;
    const own = key === 6 ? GREEN : key === 5 ? RED : CYAN;
    s.box(x, Y + 4 * H, w, H - 2, on ? DARK : BLACK, on ? CYAN : own === CYAN ? DIM : own);
    s.centered(x + Math.floor(w / 2), Y + 4 * H + 5, label, on ? WHITE : own, true);
  });
  s.centered(160, 164, s.tr(pad ? 'N_OSK_HELP' : 'N_INPUT_HELP'), GREY, true);
  if (!pad) s.centered(160, 178, s.tr('N_LAYOUT').replace('%s', 'US'), GREY, true);
  foot(s, { keyboard: !pad, pads: pad ? 1 : 0 });
}

// a step of the swap with its detail line and progress (Ui::step, Ui::progress)
function step(s, title, detail, percent) {
  panel(s);
  s.centered(160, 82, s.tr(title), WHITE, s.tr(title).length > 33);
  s.centered(160, 98, detail, CYAN, true);
  s.box(40, 124, 240, 18, PANEL, DIM);
  s.fill(42, 126, Math.floor((236 * percent) / 100), 14, CYAN);
  s.centered(160, 150, percent + '%', WHITE);
}

// Proposal for the foot of the menu: keys and functions in a grid above a Spectrum stripe, then the
// foot (marks of keyboard and joysticks, board, site, version; video mode and filter under them).
// layout 'A': keys in cyan; 'B': keys drawn as key caps. keys: 'kbd', 'zx' (membrane) or 'pad'.
function footer(
  s,
  {
    layout,
    keys,
    board,
    video,
    keyboard = false,
    membrane = false,
    btKeyboard = false,
    pads = 0,
    mouse = false,
    bt = 0,
    btConnected = 0,
    filter,
    countdown,
  },
) {
  s.fill(0, 186, 320, 54, BLACK);
  if (countdown) {
    // the auto boot countdown takes the place of "Select an emulator"
    s.fill(0, 46, 320, 15, BLACK);
    s.centered(160, 48, s.tr('S_AUTOBOOT').replace('%d', countdown), YELLOW);
  }
  const L = LANGS.indexOf(s.lang);
  const short = {
    vid: ['Video', 'Vídeo', 'Vídeo', 'Video', 'Vidéo'][L],
    wifi: 'WiFi',
    help: ['Help', 'Ayuda', 'Ajuda', 'Aiuto', 'Aide'][L],
    filter: filter || s.tr('S_F_FILTER'),
  };
  const label = {
    emu: s.tr('S_H_EMULATOR'),
    ver: s.tr('S_H_VERSION'),
    boot: s.tr('S_H_BOOT'),
    opt: s.tr('S_H_OPTIONS'),
    ...short,
  };
  const enter = s.lang === 'fr' ? 'ENTRÉE' : 'ENTER';
  // a pad ('pad' a DB9 joystick, 'bt' a Bluetooth pad): the buttons of the menu (main/pad.cpp)
  const pad = keys === 'pad' || keys === 'bt';
  const key = {
    emu: '<>',
    ver: '^v',
    boot: pad ? 'A' : enter,
    vid: pad ? 'B' : 'V',
    opt: pad ? 'START' : 'O',
    wifi: keys === 'pad' ? 'MODE' : keys === 'bt' ? 'SELECT' : 'W',
    help: pad ? 'Y' : keys === 'zx' ? 'EDIT' : 'F1',
    filter: keys === 'pad' ? 'Z' : keys === 'bt' ? 'X' : 'F',
  };
  if (pad) label.help = 'Bluetooth';
  const cols = [
    ['emu', 'vid'],
    ['ver', 'opt'],
    ['boot', 'wifi'],
    ['help', 'filter'],
  ];
  const cap = layout === 'B' ? 4 : 0;
  const kw = k => (key[k].length === 2 && /[<^]/.test(key[k][0]) ? 14 : key[k].length * 6) + cap;
  // the filter cell is as wide as its longest name (Ui::keysGrid): the grid does not move when it changes
  const filterNames = [
    label.filter,
    s.tr('S_F_FILTER'),
    s.tr('S_STAGE_RELEASE'),
    'RC',
    'PR',
    s.tr('S_STAGE_BETA'),
    s.tr('S_STAGE_ALPHA'),
  ];
  const lw = x => (x === 'filter' ? Math.max(...filterNames.map(n => n.length)) * 6 : label[x].length * 6);
  const widths = cols.map(c => {
    const k = Math.max(...c.map(kw)),
      l = Math.max(...c.map(lw));
    return [k, l, k + 4 + l];
  });
  const total = widths.reduce((n, w) => n + w[2], 0),
    gap = Math.floor((316 - total) / 3);
  let x = 2 + Math.floor((316 - total - 3 * gap) / 2);
  const rows = layout === 'B' ? [189, 201] : [190, 202];
  cols.forEach((c, ci) => {
    c.forEach((k, r) => {
      const y = rows[r],
        w = kw(k);
      let kx = x;
      if (cap) {
        s.box(x, y - 2, w, 12, DARK, DIM);
        kx += 2;
      }
      const color = cap ? WHITE : CYAN;
      if (k === 'emu') {
        s.tri(kx + 3, y + 4, 0, color);
        s.tri(kx + 11, y + 4, 1, color);
      } else if (k === 'ver') {
        s.tri(kx + 3, y + 4, 2, color);
        s.tri(kx + 11, y + 4, 3, color);
      } else s.text(kx, y, key[k], color, true);
      s.text(x + widths[ci][0] + 4, y, label[k], k === 'filter' && filter ? AMBER : GREY, true);
    });
    x += widths[ci][2] + gap;
  });
  foot(s, { board, video, keyboard, membrane, btKeyboard, pads, mouse, bt, btConnected });
}

// Ui::message: the logo and one line (no card, no files)
function message(s, str) {
  header(s);
  s.centered(160, 110, s.tr(str), WHITE, true);
  versionLabel(s);
}

// Ui::splash and Ui::splashRow: the start-up screen, rows done so far (value '' : still working)
// step: what it is doing (Ui::splashStep), at the bottom of the panel
function splash(s, rows, step) {
  const DIMC = [85, 85, 85];
  header(s);
  s.centered(160, 50, s.tr('S_SPLASH_TITLE'), AMBER);
  s.box(28, 72, 264, 130, BLACK, DIMC);
  if (step) s.centered(160, 186, s.tr(step), GREY, true);
  rows.forEach(([label, value, color], row) => {
    const y = 82 + row * 22,
      name = s.tr(label),
      shown = value === '' ? '...' : value;
    const vx = 280 - shown.length * 8,
      dx = 40 + name.length * 8 + 8;
    s.text(40, y, name, WHITE);
    if (vx - 8 > dx) s.text(dx, y, '.'.repeat(Math.floor((vx - 8 - dx) / 8)), DIMC);
    s.text(vx, y, shown, value === '' ? AMBER : color || GREEN);
  });
  versionLabel(s);
}

// versions on GitHub (U key of the WiFi mode), as NetUi::chooseOffer
// offers: [title, version, state, fit] with fit as Fit of fingerprint.h (0 fine, 1 not in the database,
// 2 needs PSRAM, 3 no ESPectrum+ keyboard, 4 old partitions); ask: the question before a download
function versions(s, offers, sel, ask = false) {
  s.fill(0, 0, 320, 240, BLACK);
  header(s, s.tr('N_VERSIONS'), WHITE);
  const STATE = {
    new: ['N_STATE_NEW', GREEN],
    on_card: ['N_STATE_ON_CARD', GREY],
    installed: ['N_STATE_INSTALLED', CYAN],
    older: ['N_STATE_OLDER', GREY],
  };
  const WHY = [null, 'N_FIT_WHY_UNKNOWN', 'N_FIT_WHY_PSRAM', 'N_FIT_WHY_KEYBOARD', 'N_FIT_WHY_LAYOUT'];
  const tint = fit => (fit === 1 ? AMBER : RED);
  offers.forEach(([title, version, state, fit = 0], i) => {
    const y = 46 + i * 15,
      on = i === sel;
    if (on) s.box(8, y - 3, 304, 14, DARK, CYAN);
    s.text(14, y, title, on ? WHITE : GREY, true);
    s.text(80, y, version, fit ? tint(fit) : on ? WHITE : GREY, true);
    const [key, color] = STATE[state],
      st = s.tr(key),
      stX = 306 - st.length * 6;
    s.text(stX, y, st, color, true);
    if (fit) {
      const label = s.tr(fit === 1 ? 'N_FIT_UNKNOWN' : 'N_FIT_NO'),
        x = Math.max(176, 80 + (version.length + 2) * 6);
      if (x + label.length * 6 + 6 <= stX) s.text(x, y, label, tint(fit), true);
    }
  });
  const fit = offers[sel][3] || 0;
  if (fit) {
    s.box(8, 171, 304, 28, BLACK, tint(fit));
    s.centered(160, 175, s.tr(WHY[fit]), tint(fit), true);
    s.centered(160, 186, s.tr(WHY[fit] + '2'), GREY, true);
  }
  s.centered(160, 204, s.tr('N_VERSIONS_HELP'), GREY, true);
  foot(s, { keyboard: true });
  if (fit && ask) {
    s.box(16, 84, 288, 64, BLACK, tint(fit), 2);
    s.centered(160, 92, s.tr(WHY[fit]), tint(fit), true);
    s.centered(160, 108, s.tr('N_FIT_ASK'), WHITE, true);
    s.centered(160, 128, s.tr('N_FIT_KEYS'), CYAN, true);
  }
}

// the version of version.txt runs on the board; the next minor one is "new" on GitHub (as tools/web_preview.js)
const CUR = VERSION.replace(/-.*/, '');
const NEXT = CUR.replace(/^(\d+)\.(\d+)\..*/, (m, a, b) => `${a}.${Number(b) + 1}.0`);
const FIT_OFFERS = [
  ['Loader', NEXT, 'new'],
  ['ESPectrum', '1.5', 'on_card'],
  ['ESPectrum', '1.6.pr1', 'new', 1],
  ['ESPectrum', '1.4.15', 'on_card', 3],
  ['CPCESP', '1.0', 'new'],
  ['CPCESP', '0.85', 'new', 2],
  ['ESPectrum', '1.0beta5', 'new', 4],
];
const shots = [
  [
    '16-bluetooth-es',
    'es',
    s =>
      bluetooth(s, {
        pads: [
          ['8BitDo SN30 Pro', 0, false, 80],
          ['Xbox Wireless Controller', -1, false, -1],
          ['Pro Controller', 1, false, 30],
          ['Logitech K380', 2, true, 10],
        ],
        sel: 4,
      }),
  ],
  [
    '17-bluetooth-pairing-en',
    'en',
    s => bluetooth(s, { pads: [['8BitDo SN30 Pro', 0, false, 100]], sel: 2, left: 47 }),
  ],
  [
    '20-foot-bluetooth-fr',
    'fr',
    s => {
      menu(s, { sel: 0, ver: index(0, '1.4.11'), loaded: 'espectrum-1.4.11', keyboard: true, pads: 1 });
      foot(s, { board: 'TTGO VGA32', keyboard: true, pads: 1, bt: 1, btConnected: 2 });
    },
  ],
  [
    '21-foot-pairing-pt',
    'pt',
    s => {
      menu(s, { sel: 0, ver: index(0, '1.4.11'), loaded: 'espectrum-1.4.11' });
      foot(s, { board: 'ESPectrum (PSRAM)', video: 'CRT 384x288 50Hz', bt: 2 });
    },
  ],
  ['19-options-bluetooth-it', 'it', s => options(s, 17)],
  ['7-help-en', 'en', help],
  [
    '15-marks-es',
    'es',
    s =>
      menu(s, { sel: 0, ver: index(0, '1.4.11'), loaded: 'espectrum-1.4.11', keyboard: true, pads: 2, date: 20250811 }),
  ],
  ['14-help-pad-it', 'it', s => help(s, 1)],
  ['14-help-icons-es', 'es', s => help(s, 2)],
  ['14-help-versions-es', 'es', s => help(s, 3)],
  ['14-help-keys-es', 'es', s => help(s, 0)],
  [
    '12-searching-es',
    'es',
    s =>
      searching(s, [
        ['Base de firmwares', 'done', '0 nuevas de 151'],
        ['Loader', 'done', '1 nuevas de 7'],
        [
          'ESPectrum',
          'work',
          'recibiendo 46 KB',
          [
            ['GitHub', 'work'],
            ['Web', 'wait'],
          ],
        ],
        [
          'CPCESP',
          'wait',
          'en espera',
          [
            ['GitHub', 'wait'],
            ['Web', 'wait'],
          ],
        ],
        ['MSPX', 'wait', 'en espera', [['GitHub', 'wait']]],
        ['ESPeccy', 'wait', 'en espera', [['GitHub', 'wait']]],
        ['CoCo', 'wait', 'en espera', [['GitHub', 'wait']]],
        ['Mac Plus', 'wait', 'en espera', [['GitHub', 'wait']]],
      ]),
  ],
  [
    '12-search-summary-es',
    'es',
    s =>
      searchSummary(s, [
        ['Base de firmwares', 'done', 'nada nuevo'],
        ['Loader', 'done', '1 nueva'],
        ['ESPectrum', 'done', '2 nuevas'],
        ['CPCESP', 'done', 'nada nuevo'],
        ['MSPX', 'done', '1 nueva'],
        ['ESPeccy', 'fail', 'error'],
        ['CoCo', 'done', 'nada nuevo'],
      ]),
  ],
  ['13-download-es', 'es', s => download(s, 'ESPectrum.1.4.15.bin', 38, '620 KB / 1.5 MB   124 KB/s')],
  [
    '0-splash-es',
    'es',
    s =>
      splash(
        s,
        [
          ['S_SPLASH_CARD', '16 GB'],
          ['S_SPLASH_BOARD', 'TTGO VGA32', CYAN],
          ['S_SPLASH_VIDEO', 'CRT 384x288 50Hz', CYAN],
          ['S_SPLASH_EMULATORS', '3'],
          ['S_SPLASH_VERSIONS', '54'],
        ],
        'S_STEP_BLUETOOTH',
      ),
  ],
  [
    '0-splash-reading-fr',
    'fr',
    s =>
      splash(s, [
        ['S_SPLASH_CARD', '16 GB'],
        ['S_SPLASH_BOARD', 'TTGO VGA32', CYAN],
        ['S_SPLASH_VIDEO', 'VGA 640x480 60Hz', CYAN],
        ['S_SPLASH_EMULATORS', ''],
      ]),
  ],
  ['readme-versions', 'en', s => versions(s, FIT_OFFERS, 2)],
  [
    '10-flash-es',
    'es',
    s => {
      menu(s, { sel: 1, ver: index(1, '0.90.pr9'), loaded: 'espectrum-1.4.11' });
      step(s, 'S_FLASHING', 'CPCESP.0.90.pr4, desde all.zip', 47);
    },
  ],
  [
    'readme-osk',
    'en',
    s =>
      textInput(s, {
        title: s.tr('N_PASS_PROMPT').replace('%s', 'Home'),
        value: 'my-wifi',
        secret: true,
        row: 2,
        col: 4,
      }),
  ],
  [
    'osk-es',
    'es',
    s =>
      textInput(s, {
        title: s.tr('N_PASS_PROMPT').replace('%s', 'Pacman_v11'),
        value: 'Contra#2026',
        shown: true,
        page: 2,
        row: 4,
        col: 6,
      }),
  ],
  [
    'osk-es-keyboard',
    'es',
    s => textInput(s, { title: s.tr('N_NAME_PROMPT'), value: 'Pacman_v', pad: false, row: 1, col: 3 }),
  ],
  [
    'readme-wifi',
    'en',
    s =>
      wifi(s, {
        ssid: 'Home',
        ip: '192.168.1.57',
        receiving: 'ESPectrum.1.5.bin',
        percent: 62,
        events: [
          ['N_DELETED', 'ESPectrum.1.4.pr1.bin'],
          ['N_RECEIVED', 'CPCESP-1.0.zip'],
        ],
      }),
  ],
  [
    'readme-networks',
    'en',
    s =>
      networks(
        s,
        [
          ['Home', -48, false],
          ['Home-5G', -61, false],
          ['Neighbours', -79, false],
          ['Cafe guests', -70, true],
        ],
        0,
        'Home',
      ),
  ],
  [
    '9-wifi-es',
    'es',
    s => wifi(s, { ssid: 'Casa', ip: '192.168.1.57', events: [['N_RECEIVED', 'MSPX.0.28.alpha.bin']] }),
  ],
  [
    '22-upg-es',
    'es',
    s => menu(s, { sel: 0, ver: index(0, '1.5.pr3'), loaded: '', check: 'ok', origin: 'private', upg: true }),
  ],
  [
    '23-origins',
    'en',
    s => {
      s.fill(0, 0, 320, 240, BLACK);
      ['github', 'patreon', 'web', 'private'].forEach((o, i) => {
        icon(s, 120, 60 + i * 24, 'origin:' + o);
        s.text(136, 60 + i * 24, o, WHITE, true);
      });
    },
  ],
  [
    'readme-menu',
    'en',
    s =>
      menu(s, {
        tick: 90,
        sel: 0,
        ver: index(0, '1.4.11'),
        loaded: 'espectrum-1.4.11',
        countdown: 3,
        check: 'ok',
        origin: 'github',
        keyboard: true,
        pads: 1,
        bt: 1,
        btConnected: 2,
      }),
  ],
  [
    'readme-bluetooth',
    'en',
    s =>
      bluetooth(s, {
        pads: [
          ['8BitDo SN30 Pro', 0, false, 80],
          ['Xbox Wireless Controller', -1, false, -1],
          ['Pro Controller', 1, false, 30],
          ['Logitech K380', 2, true, 60],
        ],
        sel: 3,
      }),
  ],
  ['readme-help', 'en', s => help(s, 1)],
  [
    'marks-es',
    'es',
    s =>
      menu(s, {
        tick: 90,
        sel: 0,
        ver: index(0, '1.4.11'),
        loaded: 'espectrum-1.4.11',
        membrane: true,
        mouse: true,
        pads: ['atari', 'md'],
        bt: 1,
        btConnected: 1,
      }),
  ],
  [
    'marks-bt-es',
    'es',
    s =>
      menu(s, {
        tick: 90,
        sel: 0,
        ver: index(0, '1.4.11'),
        loaded: 'espectrum-1.4.11',
        keyboard: true,
        pads: ['bt', 'md'],
        bt: 1,
        btConnected: 1,
      }),
  ],
  [
    'pads-menu-db9-es',
    'es',
    s => menu(s, { tick: 90, sel: 0, ver: index(0, '1.4.11'), loaded: 'espectrum-1.4.11', pads: 1, keys: 'pad' }),
  ],
  [
    'pads-menu-bt-es',
    'es',
    s =>
      menu(s, {
        tick: 90,
        sel: 0,
        ver: index(0, '1.4.11'),
        loaded: 'espectrum-1.4.11',
        bt: 1,
        btConnected: 1,
        keys: 'bt',
      }),
  ],
  ['pads-wifi-db9-es', 'es', s => wifi(s, { ssid: 'Casa', ip: '192.168.1.57', pad: 'pad' })],
  [
    'readme-menu-one',
    'en',
    s => menu(s, { list: LIST.slice(0, 1), tick: 90, sel: 0, ver: index(0, '1.4.11'), loaded: '' }),
  ],
  ['readme-menu-two', 'en', s => menu(s, { list: LIST.slice(0, 2), tick: 90, sel: 1, ver: 0, loaded: '' })],
  ['readme-menu-empty', 'en', s => menu(s, { list: [], sel: 0, ver: 0, loaded: '' })],
  ['readme-extras-1', 'en', s => menu(s, { list: EXTRA, tick: 60, sel: 3, ver: 0, loaded: '' })],
  ['readme-extras-2', 'en', s => menu(s, { list: EXTRA, tick: 40, sel: 5, ver: 0, loaded: '' })],
  ['readme-extras-3', 'en', s => menu(s, { list: EXTRA, tick: 20, sel: 8, ver: 0, loaded: '' })],
  ['readme-sd', 'en', s => message(s, 'S_INSERT_SD')],
  [
    'readme-menu-carousel',
    'en',
    s => menu(s, { layout: 'carousel', tick: 60, sel: 0, ver: index(0, '1.4.11'), loaded: 'espectrum-1.4.11' }),
  ],
  [
    'readme-menu-cards',
    'en',
    s => menu(s, { layout: 'cards', tick: 90, sel: 0, ver: index(0, '1.4.11'), loaded: 'espectrum-1.4.11' }),
  ],
  ['readme-options', 'en', s => options(s, 4)],
  ['readme-video', 'en', s => videoModes(s, 6, 1, true)],
  ['8-scan-es', 'es', scan],
  ['7-help-es', 'es', help],
  ['help-pad-es', 'es', s => help(s, 1)],
  ['1-menu-es', 'es', s => menu(s, { sel: 0, ver: index(0, '1.4.11'), loaded: 'espectrum-1.4.11', countdown: 4 })],
  ['2-prerelease-en', 'en', s => menu(s, { sel: 1, ver: index(1, '0.90.pr9'), loaded: 'espectrum-1.4.11' })],
  ['3-incompatible-fr', 'fr', s => menu(s, { sel: 0, ver: index(0, '1.0rc1.1.villena'), loaded: '' })],
  [
    '4-copy-pt',
    'pt',
    s => {
      menu(s, { sel: 2, ver: 0, loaded: 'mspx-0.1.alpha' });
      ask(s, 'MSPX.0.1.alpha');
    },
  ],
  [
    '5-video-it',
    'it',
    s => {
      menu(s, { sel: 0, ver: index(0, '1.4.11'), loaded: '' });
      keepMode(s);
    },
  ],
  ['30-options-top-es', 'es', s => options(s, 4)],
  ['34-versions-fit-unknown-es', 'es', s => versions(s, FIT_OFFERS, 2)],
  ['35-versions-fit-no-fr', 'fr', s => versions(s, FIT_OFFERS, 3)],
  ['36-versions-fit-ask-es', 'es', s => versions(s, FIT_OFFERS, 5, true)],
  ['32-first-language-es', 'es', s => firstLanguage(s, 1, 10)],
  ['readme-first-language', 'en', s => firstLanguage(s, 0, 7)],
  ['33-first-language-fr', 'fr', s => firstLanguage(s, 4, 6)],
  ['31-options-down-es', 'es', s => options(s, 16)],
  [
    '40-menu-carousel-es',
    'es',
    s =>
      menu(s, {
        layout: 'carousel',
        tick: 60,
        sel: 0,
        ver: index(0, '1.4.11'),
        loaded: 'espectrum-1.4.11',
        countdown: 4,
      }),
  ],
  [
    '41-menu-cards-es',
    'es',
    s =>
      menu(s, { layout: 'cards', tick: 90, sel: 0, ver: index(0, '1.4.11'), loaded: 'espectrum-1.4.11', countdown: 4 }),
  ],
  ['42-wifi-ap-es', 'es', s => wifi(s, { ap: { ssid: 'ESP32-Loader', password: 'retro1234' }, ip: '192.168.4.1' })],
  [
    '27-stats-es',
    'es',
    s => {
      menu(s, {
        sel: 0,
        ver: index(0, '1.4.11'),
        loaded: 'espectrum-1.4.11',
        keyboard: true,
        bt: 1,
        btConnected: 2,
        video: 'CRT 384x288 50Hz',
      });
      statsPanel(s, [
        ['RAM', '112K/64K min 98K'],
        ['PS', '3.9M/3.9M'],
        ['CPU', '12%/34%  240 MHz'],
        ['Pil', 'main 2K btstac 3K'],
      ]);
    },
  ],
  [
    '28-stats-low-es',
    'es',
    s => {
      menu(s, { sel: 1, ver: index(1, '0.90.pr9'), loaded: '', board: 'Villena (sin PSRAM)' });
      statsPanel(s, [
        ['RAM', '19K/8K min 6K', RED],
        ['PS', '-', GREY],
        ['CPU', '71%/95%  240 MHz', AMBER],
        ['Pil', 'main 0.4K httpd 1K', RED],
      ]);
    },
  ],
  [
    '26-keyboards-es',
    'es',
    s =>
      menu(s, {
        sel: 0,
        ver: index(0, '1.4.11'),
        loaded: 'espectrum-1.4.11',
        keyboard: true,
        membrane: true,
        btKeyboard: true,
        pads: 2,
        bt: 1,
        btConnected: 2,
      }),
  ],
  [
    '24-box-es',
    'es',
    s =>
      menu(s, {
        sel: 0,
        ver: index(0, '1.4.11'),
        loaded: 'espectrum-1.4.11',
        check: 'ok',
        origin: 'github',
        date: 20250811,
      }),
  ],
  [
    '25-box-pr-es',
    'es',
    s => menu(s, { sel: 0, ver: index(0, '1.5.pr3'), loaded: '', check: 'known', origin: 'patreon', date: 20260405 }),
  ],
  ['6-crt-es', 'es', s => menu(s, { sel: 2, ver: 0, loaded: 'mspx-0.27.683.1.alpha', video: 'CRT 384x288 50Hz' })],
];
for (const e of LIST) console.log(e.key + ': ' + e.versions.join(' | '));

(async () => {
  const out = path.join(ROOT, 'out', 'preview');
  fs.mkdirSync(out, { recursive: true });
  const browser = await chromium.launch();
  const page = await browser.newPage();
  const all = [];
  // top: only the screen below that line (crops of the foot)
  const png = async (name, images, cols, scale, top = 0) => {
    const url = await page.evaluate(
      ({ images, cols, scale, top }) => {
        const c = document.createElement('canvas'),
          gap = 8,
          W = 320 * scale,
          H = (240 - top) * scale;
        c.width = cols * W + (cols - 1) * gap;
        c.height = Math.ceil(images.length / cols) * (H + gap) - gap;
        const g = c.getContext('2d');
        g.fillStyle = '#777';
        g.fillRect(0, 0, c.width, c.height);
        g.imageSmoothingEnabled = false;
        images.forEach((rgb, n) => {
          const t = document.createElement('canvas');
          t.width = 320;
          t.height = 240;
          const d = new ImageData(320, 240);
          for (let i = 0; i < 76800; i++) d.data.set([rgb[i * 3], rgb[i * 3 + 1], rgb[i * 3 + 2], 255], i * 4);
          t.getContext('2d').putImageData(d, 0, 0);
          g.drawImage(t, 0, top, 320, 240 - top, (n % cols) * (W + gap), Math.floor(n / cols) * (H + gap), W, H);
        });
        return c.toDataURL();
      },
      { images, cols, scale, top },
    );
    fs.writeFileSync(path.join(out, `${name}.png`), Buffer.from(url.split(',')[1], 'base64'));
  };
  if (process.env.FOOTER) {
    for (const layout of ['A', 'B']) {
      const sheet = [];
      for (const lang of LANGS) {
        const configs = [
          { keys: 'kbd', board: 'TTGO VGA32', video: 'VGA 384x288 60Hz', keyboard: true, pads: 2, countdown: 3 },
          { keys: 'zx', board: 'ESPectrum+', video: 'CRT 384x288 50Hz', filter: 'S_STAGE_RELEASE' },
          { keys: 'pad', board: 'Olimex SBC', video: 'VGA 720x576 50Hz', keyboard: true, pads: 1, filter: 'RC' },
        ];
        for (const c of configs) {
          const s = screen(lang);
          menu(s, { sel: 0, ver: index(0, '1.4.11'), loaded: 'espectrum-1.4.11', board: c.board, video: c.video });
          footer(s, { layout, ...c, filter: c.filter && (c.filter.startsWith('S_') ? s.tr(c.filter) : c.filter) });
          sheet.push([...s.px]);
        }
      }
      await png(`footer-${layout}`, sheet, 3, 2, 140);
      if (layout === 'A') await png('footer-A-full', sheet.slice(3, 6), 3, 2); // Spanish, whole screen
    }
    await browser.close();
    return;
  }
  // only some: PREVIEW_ONLY, a regular expression of their names
  const only = process.env.PREVIEW_ONLY ? new RegExp(process.env.PREVIEW_ONLY) : null;
  // the menu in each theme (Options, Appearance), side by side
  if (!only || only.test('themes')) {
    const sheet = [];
    for (const name of Object.keys(THEMES)) {
      setTheme(name);
      const s = screen('en');
      menu(s, { sel: 0, ver: index(0, '1.4.11'), loaded: 'espectrum-1.4.11', countdown: 4, keyboard: true });
      sheet.push([...s.px]);
    }
    setTheme(process.env.PREVIEW_THEME || 'grafito');
    await png('themes', sheet, 2, 2);
    // the name of the loader as Screen::bigLogo draws it (screen saver, thanks), for the README
    const logo = screen('en');
    logo.fill(0, 0, 320, 240, INK);
    const big = (x, y, str, f, scale, c) =>
      [...str].forEach((ch, n) => {
        for (let j = 0; j < f.h; j++)
          for (let i = 0; i < f.w; i++)
            if (f.data[ch.charCodeAt(0) * f.h + j] & (0x80 >> i))
              logo.fill(x + (n * f.w + i) * scale, y + j * scale, scale, scale, c);
      });
    const X0 = 49,
      Y0 = 8;
    logo.fill(X0, Y0, 26, 20, CYAN);
    logo.fill(X0 + 4, Y0 + 4, 18, 9, INK);
    logo.fill(X0 + 4, Y0 + 20, 18, 7, CYAN);
    for (let i = 0; i < 4; i++) logo.fill(X0 + 6 + i * 4, Y0 + 23, 2, 4, INK);
    big(X0 + 32, Y0 + 1, 'EMU', BIG, 2, CYAN);
    big(X0 + 90, Y0 + 1, 'LOADER', BIG, 2, WHITE);
    big(X0 + 192, Y0 + 15, 'ESP32', SMALL, 1, GREY);
    const url = await page.evaluate(
      rgb => {
        const W = 320,
          H = 44,
          scale = 3,
          t = document.createElement('canvas');
        t.width = W;
        t.height = H;
        const d = new ImageData(W, H);
        for (let i = 0; i < W * H; i++) d.data.set([rgb[i * 3], rgb[i * 3 + 1], rgb[i * 3 + 2], 255], i * 4);
        t.getContext('2d').putImageData(d, 0, 0);
        const c = document.createElement('canvas');
        c.width = W * scale;
        c.height = H * scale;
        const g = c.getContext('2d');
        g.imageSmoothingEnabled = false;
        g.drawImage(t, 0, 0, c.width, c.height);
        return c.toDataURL();
      },
      [...logo.px.subarray(0, 320 * 44 * 3)],
    );
    fs.writeFileSync(path.join(out, 'logo.png'), Buffer.from(url.split(',')[1], 'base64'));
  }
  for (const [name, lang, draw] of shots) {
    if (only && !only.test(name)) continue;
    const s = screen(lang);
    draw(s);
    all.push([...s.px]);
    await png(name, [all.at(-1)], 1, 3);
  }
  if (!only) await png('all', all, 2, 2);
  await browser.close();
})().catch(e => {
  console.error(e.stack);
  process.exit(1);
});
