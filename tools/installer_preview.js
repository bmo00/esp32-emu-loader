// Serves the web installer (web/) with a simulated versions.json and checks it in a browser: no
// script errors, the versions listed (test versions behind their checkbox), the MD5 the page gives
// esptool-js, in each language. Saves out/preview/installer-<lang>.png. The board itself (Web Serial)
// is not simulated: that is checked on a real board.
//   node tools/installer_preview.js
const fs = require('fs');
const http = require('http');
const path = require('path');
const crypto = require('crypto');
const { chromium } = require('playwright');

const WEB = path.join(__dirname, '..', 'web');
const OUT = path.join(__dirname, '..', 'out', 'preview');
const image = crypto.randomBytes(200000);
const VERSIONS = [
  {
    version: '1.0.0-beta1',
    tag: 'v1.0.0-beta1',
    prerelease: true,
    date: '2026-12-20',
    file: 'firmware/v1.0.0-beta1/loader-full-1.0.0-beta1.bin',
    size: image.length,
    sha256: crypto.createHash('sha256').update(image).digest('hex'),
  },
  {
    version: '1.0.0',
    tag: 'v1.0.0',
    prerelease: false,
    date: '2026-12-11',
    file: 'firmware/v1.0.0/loader-full-1.0.0.bin',
    size: image.length,
    sha256: crypto.createHash('sha256').update(image).digest('hex'),
  },
];
const TYPES = { '.html': 'text/html', '.js': 'text/javascript', '.json': 'application/json' };

const server = http.createServer((req, res) => {
  const url = decodeURIComponent(req.url.split('?')[0]);
  if (url === '/versions.json') {
    res.setHeader('Content-Type', 'application/json');
    return res.end(JSON.stringify(VERSIONS));
  }
  if (url.startsWith('/firmware/')) return res.end(image);
  const file = path.join(WEB, url === '/' ? 'index.html' : url);
  if (!file.startsWith(WEB) || !fs.existsSync(file)) {
    res.statusCode = 404;
    return res.end();
  }
  res.setHeader('Content-Type', TYPES[path.extname(file)] || 'application/octet-stream');
  fs.createReadStream(file).pipe(res);
});

let failed = 0;
const check = (ok, what) => {
  console.log(`${ok ? 'ok  ' : 'FAIL'} ${what}`);
  if (!ok) failed++;
};

server.listen(0, async () => {
  const base = `http://127.0.0.1:${server.address().port}/`;
  const browser = await chromium.launch();
  fs.mkdirSync(OUT, { recursive: true });
  for (const lang of ['en', 'es', 'pt', 'it', 'fr']) {
    const page = await browser.newPage({ viewport: { width: 900, height: 1000 }, locale: lang });
    const errors = [];
    page.on('pageerror', e => errors.push(e.message));
    page.on('console', m => {
      if (m.type() === 'error') errors.push(m.text());
    });
    await page.goto(base);
    await page.waitForFunction(() =>
      [...document.querySelectorAll('#version option')].some(o => o.value.startsWith('v')),
    );
    const stable = await page.$$eval('#version option', o => o.map(x => x.value));
    check(stable.length === 1 && stable[0] === 'v1.0.0', `${lang}: only the release by default`);
    await page.check('#tests');
    const all = await page.$$eval('#version option', o => o.map(x => x.value));
    check(all.length === 2 && all[0] === 'v1.0.0-beta1', `${lang}: test versions with the checkbox, newest first`);
    await page.uncheck('#tests');
    const title = await page.textContent('[data-t=s1]');
    const first = { en: /Choose/, es: /Elige/, pt: /Escolhe/, it: /Scegli/, fr: /Choisissez/ };
    check(first[lang].test(title), `${lang}: texts in the language`);
    check((await page.inputValue('#lang')) === lang, `${lang}: the language menu shows it`);
    check(
      (await page.$$eval('[data-t=driver] a', a => a.map(x => x.href))).join() ===
        'https://www.wch-ic.com/downloads/CH341SER_ZIP.html,https://www.silabs.com/developers/usb-to-uart-bridge-vcp-drivers',
      `${lang}: the drivers of CH340 and CP210x are links`,
    );
    check(
      (await page.getAttribute('header a.repo', 'href')) === 'https://github.com/bmo00/emu-loader-esp32',
      `${lang}: the repository in the header`,
    );
    check(
      (await page.isDisabled('#install')) && (await page.isDisabled('#backup')),
      `${lang}: board actions wait for a connection`,
    );
    // the microSD card must be out before anything touches the board
    check(await page.isDisabled('#connect'), `${lang}: Connect waits for the card to be out`);
    await page.check('#sdout');
    const serial = await page.evaluate(() => 'serial' in navigator);
    check((await page.isDisabled('#connect')) === !serial, `${lang}: Connect once the card is out`);
    const notes = await page.getAttribute('#notes a', 'href');
    check(notes && notes.endsWith('/releases/tag/v1.0.0'), `${lang}: link to the notes`);
    for (const n of [0, 63, 64, 1000, 65537]) {
      const data = crypto.randomBytes(n);
      const got = await page.evaluate(d => window.md5hex(new Uint8Array(d)), [...data]);
      check(got === crypto.createHash('md5').update(data).digest('hex'), `${lang}: MD5 of ${n} bytes`);
    }
    await page.screenshot({ path: path.join(OUT, `installer-${lang}.png`), fullPage: true });
    check(errors.length === 0, `${lang}: no script errors${errors.length ? ': ' + errors.join(' | ') : ''}`);
    await page.close();
  }
  await browser.close();
  server.close();
  console.log(failed ? `${failed} checks failed` : 'all checks passed');
  process.exit(failed ? 1 : 0);
});
