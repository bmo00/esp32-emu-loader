// Renders frames of the thanks demo (main/demo.cpp, built for the PC) into out/preview/demo.png.
// Needs out/assets (make_assets.js) for the logo. Run: tools/demo_preview.sh
const fs = require('fs');
const path = require('path');
const { chromium } = require('playwright');
const ROOT = path.join(__dirname, '..');
const [raw, times] = [process.argv[2], process.argv.slice(3).map(Number)];
const frames = fs.readFileSync(raw);
const logo = fs.readFileSync(path.join(ROOT, 'out/assets/logo.img'));

(async () => {
  const browser = await chromium.launch();
  const page = await browser.newPage();
  const url = await page.evaluate(
    ({ frames, logo, count }) => {
      const W = 160,
        H = 120,
        scale = 2,
        gap = 8,
        cols = 3;
      const c = document.createElement('canvas');
      c.width = cols * 320 * scale + (cols - 1) * gap;
      c.height = Math.ceil(count / cols) * (240 * scale + gap) - gap;
      const g = c.getContext('2d');
      g.fillStyle = '#777';
      g.fillRect(0, 0, c.width, c.height);
      g.imageSmoothingEnabled = false;
      const lw = logo[4] | (logo[5] << 8),
        lh = logo[6] | (logo[7] << 8);
      for (let f = 0; f < count; f++) {
        const t = document.createElement('canvas');
        t.width = 320;
        t.height = 240;
        const d = new ImageData(320, 240);
        for (let y = 0; y < 240; y++)
          for (let x = 0; x < 320; x++) {
            const s = (f * W * H + (y >> 1) * W + (x >> 1)) * 3,
              o = (y * 320 + x) * 4;
            d.data[o] = frames[s];
            d.data[o + 1] = frames[s + 1];
            d.data[o + 2] = frames[s + 2];
            d.data[o + 3] = 255;
          }
        // logo on top at full resolution, as the loader does
        const lx = (320 - lw) >> 1,
          ly = 6;
        for (let y = 0; y < lh; y++)
          for (let x = 0; x < lw; x++) {
            const p = logo[8 + y * lw + x];
            if (!(p >> 6)) continue;
            const o = ((ly + y) * 320 + lx + x) * 4;
            d.data[o] = (p & 3) * 85;
            d.data[o + 1] = ((p >> 2) & 3) * 85;
            d.data[o + 2] = ((p >> 4) & 3) * 85;
          }
        t.getContext('2d').putImageData(d, 0, 0);
        g.drawImage(
          t,
          (f % cols) * (320 * scale + gap),
          Math.floor(f / cols) * (240 * scale + gap),
          320 * scale,
          240 * scale,
        );
      }
      return c.toDataURL();
    },
    { frames: [...frames], logo: [...logo], count: times.length },
  );
  fs.mkdirSync(path.join(ROOT, 'out/preview'), { recursive: true });
  fs.writeFileSync(path.join(ROOT, 'out/preview/demo.png'), Buffer.from(url.split(',')[1], 'base64'));
  await browser.close();
})().catch(e => {
  console.error(e.stack);
  process.exit(1);
});
