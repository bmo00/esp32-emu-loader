// Draws the keyboards of docs/<lang>/keyboards.md: a Spanish PC keyboard (ISO, with Ñ) with what each
// key does in ESPectrum, CPCESP and MSPX. Only the keyboards: what the colours mean is in the docs.
// Output: docs/images/keyboard-<emulator>-<lang>.png. Usage: node tools/keyboards.js
const path = require('path');
const { chromium } = require('playwright');

const OUT = path.join(__dirname, '..', 'docs', 'images');
const U = 84; // one key, in pixels
const GAP = 4;

// ---- The keyboard: 105 keys of a Spanish ISO keyboard, by their legends ----

const rows = [];
let x = 0;
let y = 0;
const key = (label, w = 1, opts = {}) => {
  rows.push({ label, x, y, w, h: opts.h || 1, ...opts });
  x += w;
};
const gap = w => {
  x += w;
};
key('Esc');
gap(1);
['F1', 'F2', 'F3', 'F4'].forEach(k => key(k));
gap(0.5);
['F5', 'F6', 'F7', 'F8'].forEach(k => key(k));
gap(0.5);
['F9', 'F10', 'F11', 'F12'].forEach(k => key(k));
gap(0.25);
key('Imp Pnt');
key('Bloq Despl');
key('Pausa');
y = 1.4;
x = 0;
key('º');
'1234567890'.split('').forEach(k => key(k));
key("'");
key('¡');
key('⌫', 2);
gap(0.25);
key('Insert');
key('Inicio');
key('Re Pág');
gap(0.25);
key('Bloq Num');
['/', '*', '-'].forEach(k => key(k, 1, { pad: true }));
y += 1;
x = 0;
key('Tab', 1.5);
'QWERTYUIOP'.split('').forEach(k => key(k));
key('`');
key('+');
key('Intro', 1.5, { enterTop: true });
gap(0.25);
key('Supr');
key('Fin');
key('Av Pág');
gap(0.25);
['7', '8', '9'].forEach(k => key(k, 1, { pad: true }));
key('+', 1, { pad: true, h: 2 });
y += 1;
x = 0;
key('Bloq Mayús', 1.75);
'ASDFGHJKL'.split('').forEach(k => key(k));
key('Ñ');
key('´');
key('Ç');
gap(1.25 + 0.25 + 3 + 0.25); // the bottom of the ISO Enter is drawn with its top
['4', '5', '6'].forEach(k => key(k, 1, { pad: true }));
y += 1;
x = 0;
key('Shift', 1.25);
key('<');
'ZXCVBNM'.split('').forEach(k => key(k));
key(',');
key('.');
key('-');
key('Shift', 2.75, { right: true });
gap(0.25 + 1);
key('↑');
gap(1 + 0.25);
['1', '2', '3'].forEach(k => key(k, 1, { pad: true }));
key('Intro', 1, { pad: true, h: 2 });
y += 1;
x = 0;
key('Ctrl', 1.25);
key('Win', 1.25);
key('Alt', 1.25);
key('Espacio', 6.25);
key('Alt Gr', 1.25);
key('Win', 1.25, { right: true });
key('Menú', 1.25);
key('Ctrl', 1.25, { right: true });
gap(0.25);
['←', '↓', '→'].forEach(k => key(k));
gap(0.25);
key('0', 2, { pad: true });
key('.', 1, { pad: true });

// ---- What a key shows ----

const esc = s => String(s).replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');
// a key of the PC with what it does: an emulator function (fn), a key of the machine that is not a
// character (special), the joystick (joy), or nothing (off)
const labelled = (kind, pc, what) => ({
  kind,
  html: `<div class="pc">${esc(pc)}</div><div class="mid">${esc(what)}</div>`,
});
const off = pc => ({ kind: 'off', html: `<div class="pc">${esc(pc)}</div>` });
// a character key of the machine: its legend, and what SHIFT gives over it (CPC, MSX)
const shifted = (pc, main, shift) => ({
  kind: 'machine',
  html:
    `<div class="pc">${esc(pc)}</div><div class="char"><span class="sh">${esc(shift)}</span>` +
    `<span class="big${main.length > 2 ? ' small' : ''}">${esc(main)}</span></div>`,
});
// a PC legend that is not the character of the machine is shown in its corner
const corner = (label, main) => (/^[A-Z0-9]$/.test(label) || main === label ? '' : label);

// ---- ESPectrum: the ZX Spectrum 48K keyboard ----

// letter: keyword (K mode), symbol (SYMBOL SHIFT), E mode (green, above), E + SYMBOL SHIFT (red, below)
const ZX = {
  Q: ['PLOT', '<=', 'SIN', 'ASN'],
  W: ['DRAW', '<>', 'COS', 'ACS'],
  E: ['REM', '>=', 'TAN', 'ATN'],
  R: ['RUN', '<', 'INT', 'VERIFY'],
  T: ['RAND', '>', 'RND', 'MERGE'],
  Y: ['RETURN', 'AND', 'STR$', '['],
  U: ['IF', 'OR', 'CHR$', ']'],
  I: ['INPUT', 'AT', 'CODE', 'IN'],
  O: ['POKE', ';', 'PEEK', 'OUT'],
  P: ['PRINT', '"', 'TAB', '©'],
  A: ['NEW', 'STOP', 'READ', '~'],
  S: ['SAVE', 'NOT', 'RESTORE', '|'],
  D: ['DIM', 'STEP', 'DATA', '\\'],
  F: ['FOR', 'TO', 'SGN', '{'],
  G: ['GO TO', 'THEN', 'ABS', '}'],
  H: ['GO SUB', '↑', 'SQR', 'CIRCLE'],
  J: ['LOAD', '-', 'VAL', 'VAL$'],
  K: ['LIST', '+', 'LEN', 'SCREEN$'],
  L: ['LET', '=', 'USR', 'ATTR'],
  Z: ['COPY', ':', 'LN', 'BEEP'],
  X: ['CLEAR', '£', 'EXP', 'INK'],
  C: ['CONT', '?', 'LPRINT', 'PAPER'],
  V: ['CLS', '/', 'LLIST', 'FLASH'],
  B: ['BORDER', '*', 'BIN', 'BRIGHT'],
  N: ['NEXT', ',', 'INKEY$', 'OVER'],
  M: ['PAUSE', '.', 'PI', 'INVERSE'],
};
// digit: CAPS SHIFT (white, above), symbol, colour (E mode), E + SYMBOL SHIFT
const ZX_DIGITS = {
  1: ['EDIT', '!', 'BLUE', 'DEF FN'],
  2: ['CAPS LOCK', '@', 'RED', 'FN'],
  3: ['TRUE VID', '#', 'MAGENTA', 'LINE'],
  4: ['INV VID', '$', 'GREEN', 'OPEN #'],
  5: ['←', '%', 'CYAN', 'CLOSE #'],
  6: ['↓', '&', 'YELLOW', 'MOVE'],
  7: ['↑', "'", 'WHITE', 'ERASE'],
  8: ['→', '(', '', 'POINT'],
  9: ['GRAPHICS', ')', '', 'CAT'],
  0: ['DELETE', '_', 'BLACK', 'FORMAT'],
};
const ESPECTRUM_KEYS = {
  Esc: 'BREAK',
  º: 'EDIT',
  Tab: 'EXTEND MODE',
  'Bloq Mayús': 'CAPS LOCK',
  '⌫': 'DELETE',
  Intro: 'ENTER',
  Shift: 'CAPS SHIFT',
  Ctrl: 'SYMBOL SHIFT',
  Espacio: 'SPACE',
  ',': ',',
  '.': '.',
  "'": '" *',
  '←': '← (CS+5)',
  '↓': '↓ (CS+6)',
  '↑': '↑ (CS+7)',
  '→': '→ (CS+8)',
};
const ESPECTRUM_FN = {
  es: {
    F1: 'Menú',
    F2: 'Snapshots',
    F3: 'Discos',
    F4: 'Cintas',
    F5: 'Play/Stop cinta',
    F6: 'Snapshots ESP',
    F7: 'Guardado rápido',
    F8: 'Estadísticas',
    F9: 'Volumen −',
    F10: 'Volumen +',
    F11: 'Reset',
    F12: 'Reset ESP32',
    'Imp Pnt': 'Captura BMP',
    'Bloq Despl': 'Cursores = joystick',
    Pausa: 'Pausa',
  },
  en: {
    F1: 'Menu',
    F2: 'Snapshots',
    F3: 'Disks',
    F4: 'Tapes',
    F5: 'Tape play/stop',
    F6: 'ESP snapshots',
    F7: 'Quick save',
    F8: 'Stats',
    F9: 'Volume −',
    F10: 'Volume +',
    F11: 'Reset',
    F12: 'ESP32 reset',
    'Imp Pnt': 'BMP capture',
    'Bloq Despl': 'Cursors = joystick',
    Pausa: 'Pause',
  },
};
// the numeric keypad: a joystick (Kempston, Sinclair or cursors, by the options); its fire is Alt Gr,
// the second fire the right Win or the Menu key
const ESPECTRUM_PAD = { 8: '↑', 4: '←', 5: '↓', 6: '→', 2: '↓' };
const FIRE = { es: 'Disparo', en: 'Fire' };

function espectrum(k, lang) {
  const L = k.label;
  if (k.pad) {
    return ESPECTRUM_PAD[L] ? labelled('joy', L, ESPECTRUM_PAD[L]) : off(L);
  }
  if (L === 'Alt Gr') return labelled('joy', L, `${FIRE[lang]} 1`);
  if ((L === 'Win' && k.right) || L === 'Menú') return labelled('joy', L, `${FIRE[lang]} 2`);
  if (L === 'Fin') return labelled('fn', L, ESPECTRUM_FN[lang].Pausa);
  if (ZX[L]) {
    const [keyword, symbol, ext, extSymbol] = ZX[L];
    return {
      kind: 'machine',
      html:
        `<div class="e">${esc(ext)}</div><div class="row"><span class="big">${L}</span>` +
        `<span class="ss">${esc(symbol)}</span></div><div class="kw">${esc(keyword)}</div>` +
        `<div class="es">${esc(extSymbol)}</div>`,
    };
  }
  if (ZX_DIGITS[L]) {
    const [caps, symbol, colour, extSymbol] = ZX_DIGITS[L];
    return {
      kind: 'machine',
      html:
        `<div class="e">${esc(colour)}</div><div class="cs">${esc(caps)}</div><div class="row">` +
        `<span class="big">${L}</span><span class="ss">${esc(symbol)}</span></div>` +
        `<div class="es">${esc(extSymbol)}</div>`,
    };
  }
  if (ESPECTRUM_FN[lang][L]) return labelled('fn', L, ESPECTRUM_FN[lang][L]);
  if (ESPECTRUM_KEYS[L]) return labelled('special', L, ESPECTRUM_KEYS[L]);
  return off(L);
}

// ---- CPCESP: the Amstrad CPC keyboard ----

// key of the PC -> [key of the CPC, with SHIFT]: by place, as on a CPC keyboard
const CPC = {
  º: ['\\', '`'],
  1: ['1', '!'],
  2: ['2', '"'],
  3: ['3', '#'],
  4: ['4', '$'],
  5: ['5', '%'],
  6: ['6', '&'],
  7: ['7', "'"],
  8: ['8', '('],
  9: ['9', ')'],
  0: ['0', '_'],
  "'": ['-', '='],
  '¡': ['^', '£'],
  '`': ['@', '|'],
  '+': ['[', '{'],
  Ñ: [':', '*'],
  '´': [';', '+'],
  Ç: [']', '}'],
  '<': [']', '}'],
  ',': [',', '<'],
  '.': ['.', '>'],
  '-': ['/', '?'],
};
for (const c of 'QWERTYUIOPASDFGHJKLZXCVBNM') CPC[c] = [c, ''];
const CPC_KEYS = {
  Esc: 'ESC',
  '⌫': 'DEL',
  Tab: 'TAB',
  'Bloq Mayús': 'CAPS LOCK',
  Intro: 'RETURN',
  Shift: 'SHIFT',
  Ctrl: 'CONTROL',
  Espacio: 'SPACE',
  Supr: 'CLR',
  Fin: 'COPY',
  Menú: 'COPY',
  '←': '←',
  '↓': '↓',
  '↑': '↑',
  '→': '→',
};
const CPC_FN = {
  es: {
    F1: 'Menú',
    F2: 'Ficheros',
    F3: 'Ficheros',
    F4: 'Unidad A / B',
    F5: 'Cinta Play/Stop',
    F6: 'Snapshots',
    F7: 'Snapshot rápido',
    F8: 'OSD CPU y cinta',
    F9: 'Volumen −',
    F10: 'Volumen +',
    F11: 'Reset',
    F12: 'Reset ESP32',
    'Imp Pnt': 'Captura BMP',
    'Bloq Despl': 'Cursores = joystick',
    Pausa: 'Pausa',
  },
  en: {
    F1: 'Menu',
    F2: 'Files',
    F3: 'Files',
    F4: 'Drive A / B',
    F5: 'Tape play/stop',
    F6: 'Snapshots',
    F7: 'Quick snapshot',
    F8: 'CPU and tape OSD',
    F9: 'Volume −',
    F10: 'Volume +',
    F11: 'Reset',
    F12: 'ESP32 reset',
    'Imp Pnt': 'BMP capture',
    'Bloq Despl': 'Cursors = joystick',
    Pausa: 'Pause',
  },
};
// the numeric keypad: the function keys of the CPC
const CPC_PAD = { 0: 'f0', 1: 'f1', 2: 'f2', 3: 'f3', 4: 'f4', 5: 'f5', 6: 'f6', 7: 'f7', 8: 'f8', 9: 'f9' };
Object.assign(CPC_PAD, { '.': 'f.', Intro: 'ENTER' });

function cpcesp(k, lang) {
  const L = k.label;
  if (k.pad) return CPC_PAD[L] ? labelled('machine', L, CPC_PAD[L]) : off(L);
  if (L === 'Alt Gr') return labelled('joy', L, `${FIRE[lang]} 2`);
  if (L === 'Win' && k.right) return labelled('joy', L, `${FIRE[lang]} 1`);
  if (CPC[L]) return shifted(corner(L, CPC[L][0]), ...CPC[L]);
  if (CPC_FN[lang][L]) return labelled('fn', L, CPC_FN[lang][L]);
  if (CPC_KEYS[L]) return labelled('special', L, CPC_KEYS[L]);
  return off(L);
}

// ---- MSPX: the MSX keyboard ----

// It reads the keys of FabGL with no layout of its own (US): on a Spanish keyboard the place counts
const MSX = {
  º: ['`', '~'],
  1: ['1', '!'],
  2: ['2', '@'],
  3: ['3', '#'],
  4: ['4', '$'],
  5: ['5', '%'],
  6: ['6', '^'],
  7: ['7', '&'],
  8: ['8', '*'],
  9: ['9', '('],
  0: ['0', ')'],
  "'": ['-', '_'],
  '¡': ['=', '+'],
  '`': ['[', '{'],
  '+': [']', '}'],
  Ñ: [';', ':'],
  '´': ["'", '"'],
  Ç: ['DEAD', ''],
  '<': ['DEAD *', ''],
  ',': [',', '<'],
  '.': ['.', '>'],
  '-': ['/', '?'],
};
for (const c of 'QWERTYUIOPASDFGHJKLZXCVBNM') MSX[c] = [c, ''];
const MSX_KEYS = {
  Esc: 'ESC',
  '⌫': 'BS',
  Tab: 'TAB',
  'Bloq Mayús': 'CAPS',
  Intro: 'RETURN',
  Shift: 'SHIFT',
  Espacio: 'SPACE',
  Alt: 'GRAPH',
  'Alt Gr': 'CODE',
  Fin: 'STOP',
  Inicio: 'HOME',
  Insert: 'INS',
  Supr: 'DEL',
  '←': '←',
  '↓': '↓',
  '↑': '↑',
  '→': '→',
  F1: 'F1',
  F2: 'F2',
  F3: 'F3',
  F4: 'F4',
  F5: 'F5',
};
const MSX_FN = {
  es: {
    F6: 'Menú *',
    F7: 'Cartucho',
    F8: 'OSD',
    F9: 'Volumen −',
    F10: 'Volumen +',
    F11: 'Reset',
    F12: 'Reset ESP32',
    Pausa: 'Pausa',
  },
  en: {
    F6: 'Menu *',
    F7: 'Cartridge',
    F8: 'OSD',
    F9: 'Volume −',
    F10: 'Volume +',
    F11: 'Reset',
    F12: 'ESP32 reset',
    Pausa: 'Pause',
  },
};
// the numeric keypad: the keypad of the MSX with Num Lock; without it, joystick 1
const MSX_PAD = { 8: '8 ↑', 4: '4 ←', 5: '5 ↓', 6: '6 →', 2: '2 ↓', Intro: ', / RETURN' };

function mspx(k) {
  const L = k.label;
  if (k.pad) return L === 'Bloq Num' ? off(L) : labelled('joy', L, MSX_PAD[L] || L);
  if (L === 'Ctrl') return labelled('special', L, k.right ? 'SELECT' : 'CTRL');
  if (MSX[L]) return shifted(corner(L, MSX[L][0]), ...MSX[L]);
  if (MSX_KEYS[L]) return labelled('special', L, MSX_KEYS[L]);
  return off(L);
}
const mspxFn = (k, lang) =>
  MSX_FN[lang][k.label] && !k.pad ? labelled('fn', k.label, MSX_FN[lang][k.label]) : mspx(k);

// ---- Drawing ----

const CSS = `
body{margin:0;background:#15171c;font-family:"DejaVu Sans",sans-serif;color:#ddd}
.frame{display:inline-block;padding:14px}
.kb{position:relative}
.key{position:absolute;box-sizing:border-box;border-radius:7px;padding:4px 5px;background:#2a2d34;
  border:1px solid #3a3e47;overflow:hidden;display:flex;flex-direction:column;justify-content:space-between}
.key.iso{clip-path:polygon(0 0,100% 0,100% 100%,${0.25 * U}px 100%,${0.25 * U}px ${U - GAP}px,0 ${U - GAP}px)}
.machine{background:#1d1d1f;border-color:#444}
.e{color:#3fcf5a;font-size:11px;font-weight:bold;text-align:center;min-height:13px}
.cs{color:#fff;font-size:10.5px;text-align:center;font-weight:bold}
.row{display:flex;justify-content:space-between;align-items:baseline}
.big{font-size:20px;color:#fff;font-weight:bold}
.ss{font-size:14px;color:#ff5a4f;font-weight:bold}
.kw{color:#fff;font-size:11px;text-align:center;font-weight:bold}
.es{color:#ff5a4f;font-size:10.5px;text-align:center;font-weight:bold}
.char{flex:1;display:flex;flex-direction:column;justify-content:center;align-items:center;line-height:1.05}
.char .sh{color:#9aa3b0;font-size:15px;min-height:16px}.char .big{font-size:24px}.char .big.small{font-size:14px}
.pc{font-size:11px;color:#9aa3b0}
.mid{font-size:12px;font-weight:bold;text-align:center;flex:1;display:flex;align-items:center;justify-content:center;
  line-height:1.15}
.machine .mid{color:#fff;font-size:18px}
.fn{background:#1f3550;border-color:#2f5584} .fn .mid{color:#9fd0ff}
.special{background:#4a3a12;border-color:#7a5f1c} .special .mid{color:#ffd76a}
.joy{background:#1e3d2c;border-color:#2f6b49} .joy .mid{color:#8fe3b0}
.off{opacity:.45}`;

function page(body, lang) {
  let keys = '';
  for (const k of rows) {
    const b = body(k, lang);
    const h = (k.enterTop ? 2 : k.h) * U - GAP;
    const style = `left:${k.x * U}px;top:${k.y * U}px;width:${k.w * U - GAP}px;height:${h}px`;
    keys += `<div class="key ${b.kind}${k.enterTop ? ' iso' : ''}" style="${style}">${b.html}</div>`;
  }
  const w = 22.5 * U;
  const h = 6.4 * U;
  return `<!doctype html><meta charset="utf-8"><style>${CSS}</style>
<div class="frame"><div class="kb" style="width:${w}px;height:${h}px">${keys}</div></div>`;
}

const EMULATORS = { espectrum, cpcesp, mspx: mspxFn };

(async () => {
  const browser = await chromium.launch();
  const p = await browser.newPage({
    viewport: { width: Math.ceil(22.5 * U) + 40, height: Math.ceil(6.4 * U) + 40 },
    deviceScaleFactor: 2,
  });
  for (const [name, body] of Object.entries(EMULATORS))
    for (const lang of ['es', 'en']) {
      await p.setContent(page(body, lang));
      const file = path.join(OUT, `keyboard-${name}-${lang}.png`);
      await (await p.$('.frame')).screenshot({ path: file });
      console.log(file);
    }
  await browser.close();
})();
