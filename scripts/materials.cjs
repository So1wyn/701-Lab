// Original surfaces for the shared build. The scene retains its original UV layout.
// Generated from an empty canvas, without loading any image or making requests.
const { chromium } = require('playwright-core');
const fs = require('node:fs');
const path = require('node:path');
const root = path.join(__dirname, '..');
const web = path.join(root, 'web', 'assets');
const sources = path.join(root, '.qa', 'SourceArt');

function generateSheet(id) {
  const canvas = document.createElement('canvas');
  const sky = id < 0,
    stone = id < 10 && !sky;
  const W = (canvas.width = sky ? 512 : stone ? 1024 : 768);
  const H = (canvas.height = sky ? 512 : stone ? 1024 : 1366);
  const ctx = canvas.getContext('2d', { alpha: false });
  let s = 701123 + id * 37;
  const rand = () => (s = (Math.imul(1664525, s) + 1013904223) >>> 0) / 4294967296;
  const mix = (a, b, t) => a + (b - a) * t;
  const noise = (size) => {
    const grid = Float32Array.from({ length: size * size }, () => rand() - 0.5);
    const at = (x, y) => grid[(y % size) * size + (x % size)];
    return (u, v) => {
      const x = u * size,
        y = v * size,
        a = Math.floor(x),
        b = Math.floor(y);
      return mix(mix(at(a, b), at(a + 1, b), x - a), mix(at(a, b + 1), at(a + 1, b + 1), x - a), y - b);
    };
  };
  const fill = (color, x, y, w, h) => {
    ctx.fillStyle = color;
    ctx.fillRect(x, y, w, h);
  };
  if (stone) {
    // Clouded warm-grey porcelain at several scales, with fine mineral grain.
    const octaves = [8, 20, 51, 104, 280].map(noise);
    const pixels = ctx.createImageData(W, H);
    for (let y = 0; y < H; y++)
      for (let x = 0; x < W; x++) {
        const u = x / W,
          v = y / H,
          i = 4 * (x + W * y);
        const [a, b, c, d, e] = octaves.map((n) => n(u, v));
        const f = 175 + a * 17 + b * 22 + c * 14 + d * 11 + e * 9 + (rand() - 0.5) * 12;
        pixels.data.set([f + 1 + b * 4, f + 1, f - 2 - b * 6, 255], i);
      }
    ctx.putImageData(pixels, 0, 0);
  } else if (sky) {
    // Simple synthetic studio environment. No location imagery.
    const face = -id;
    const g = ctx.createLinearGradient(0, 0, 0, H);
    if (face === 5 || face === 6) {
      g.addColorStop(0, face === 5 ? '#cfced0' : '#787979');
      g.addColorStop(1, face === 5 ? '#94969c' : '#9d9f9e');
    } else {
      for (const [p, c] of [
        [0, '#a4a5ae'],
        [0.31, '#d7d6d3'],
        [0.58, '#a3a4a7'],
        [0.8, '#63656a'],
        [1, '#898989'],
      ])
        g.addColorStop(p, c);
    }
    fill(g, 0, 0, W, H);
    if (face === 5) {
      for (let x = 30; x < W; x += 146) for (let y = 60; y < H; y += 260) fill('#fffefd', x, y, 70, 117);
    } else if (face < 5) {
      for (let n = 0; n < 7; n++)
        fill(face === 3 ? '#ede7de' : '#42474e55', 8 + n * 74, 153, 57, face === 3 ? 192 : 131);
      fill('#ced0cf', 0, 298, W, 6);
      for (let n = 0; n < 4; n++) fill('#f9fbff', 26 + n * 137, 47, 90, 24);
    }
  } else {
    fill('#cbd0d2', 0, 0, W, H);
    ctx.save();
    ctx.scale(W, H);
    if (id === 18 || id === 23) {
      // A pair of unlabelled engineering displays with fictional waveform and bar data.
      const [x, y, w, h] = id === 18 ? [0.55, 0.422, 0.32, 0.163] : [0.039, 0.412, 0.427, 0.164];
      ctx.save();
      ctx.translate(x, y);
      ctx.scale(w, h);
      const g = ctx.createLinearGradient(0, 0, 1, 1);
      g.addColorStop(0, '#071323');
      g.addColorStop(1, '#131428');
      fill(g, 0, 0, 1, 1);
      for (let i = 0; i < 20; i++) {
        fill('#1a2940', i * 0.05, 0, 0.002, 1);
        fill('#1a2940', 0, i * 0.05, 1, 0.002);
      }
      fill('#1e3358', 0.09, 0.18, 0.83, 0.065);
      fill('#528bcc', 0.1, 0.2, 0.128, 0.018);
      for (let i = 0; i < 4; i++) fill('#6684bd', 0.68 + i * 0.051, 0.2, 0.028, 0.018);
      for (let i = 0; i < 18; i++) {
        const h = 0.08 + 0.15 * rand();
        fill(i === 7 ? '#f9af54' : '#344e89', 0.112 + i * 0.028, 0.82 - h, 0.018, h);
      }
      for (let i = 0; i < 2; i++) {
        ctx.beginPath();
        ctx.strokeStyle = i ? '#f8a257' : '#6bd3ff';
        ctx.lineWidth = 0.006;
        for (let j = 0; j < 110; j++) {
          const t = j / 110;
          ctx.lineTo(
            0.11 + t * 0.5,
            0.418 + 0.092 * Math.sin(18 * t + i * 3 + id) * Math.cos(5 * t) + i * 0.044
          );
        }
        ctx.stroke();
      }
      ctx.beginPath();
      ctx.strokeStyle = '#456bac';
      ctx.lineWidth = 0.03;
      ctx.arc(0.77, 0.47, 0.098, 0, 5);
      ctx.stroke();
      for (let i = 0; i < 4; i++) fill('#415781', 0.68, 0.65 + 0.039 * i, 0.12 + rand() * 0.082, 0.015);
      ctx.restore();
    }
    // Neutral stationery, equipment trim and abstract notices in the mesh UV islands.
    const labels = {
      16: [0.78, 0.549, 0.22, 0.06],
      18: [0.65, 0.606, 0.31, 0.089],
      19: [0.55, 0.17, 0.28, 0.218],
      21: [0.26, 0.22, 0.45, 0.471],
      22: [0.71, 0.414, 0.24, 0.082],
      23: [0.32, 0.577, 0.17, 0.05],
      25: [0.757, 0.416, 0.13, 0.028],
      39: [0.66, 0.91, 0.15, 0.1],
      42: [0.77, 0.79, 0.082, 0.054],
    };
    const [x, y, w, h] = labels[id];
    ctx.translate(x, y);
    ctx.scale(w, h);
    fill('#ddded9', 0, 0, 1, 1);
    fill('#37496b', 0.054, 0.086, 0.89, 0.108);
    fill('#d8933c', 0.06, 0.235, 0.14, 0.53);
    for (let i = 0; i < 6; i++)
      fill(i === 0 ? '#687a96' : '#a7b1b6', 0.25, 0.26 + i * 0.088, 0.44 + rand() * 0.235, 0.021);
    ctx.restore();
  }
  return {
    web: canvas.toDataURL(sky ? 'image/jpeg' : 'image/webp', 0.94),
    png: sky ? null : canvas.toDataURL('image/png'),
  };
}

(async () => {
  fs.mkdirSync(sources, { recursive: true });
  const browser = await chromium.launch({
    channel: process.env.BROWSER_CHANNEL || 'msedge',
    headless: true,
    args: ['--disable-background-networking'],
  });
  try {
    const page = await browser.newPage({ offline: true });
    const write = (dest, data) => fs.writeFileSync(dest, Buffer.from(data.split(',')[1], 'base64'));
    for (const id of [6, 7, 8, 16, 18, 19, 21, 22, 23, 25, 39, 42, -1, -2, -3, -4, -5, -6]) {
      const { web: uri, png } = await page.evaluate(generateSheet, id);
      const stem = (id < 0 ? 'env' : 'T_Ref') + String(Math.abs(id)).padStart(2, '0');
      write(path.join(web, stem + (id < 0 ? '.jpg' : '.webp')), uri);
      if (png) write(path.join(sources, stem + '.png'), png);
    }
    console.log('Created 12 procedural textures and 6 studio environment faces');
  } finally {
    await browser.close();
  }
})().catch((error) => {
  console.error(error);
  process.exitCode = 1;
});
