const { chromium } = require('playwright-core');
const fs = require('node:fs'),
  path = require('node:path'),
  { pathToFileURL } = require('node:url'),
  assert = require('node:assert/strict');
const root = path.resolve(__dirname, '..'),
  out = path.join(root, '.qa'),
  offline = path.join(out, 'isolated');
fs.mkdirSync(offline, { recursive: true });
const file = path.join(offline, '701 实验室.html');
fs.copyFileSync(path.join(root, '701-Lab.html'), file);
const mode = process.argv[2] || 'all';
const errors = [],
  network = [];
let browser;
(async () => {
  browser = await chromium.launch({
    channel: process.env.BROWSER_CHANNEL || 'msedge',
    headless: true,
    args: [
      '--enable-webgl',
      '--ignore-gpu-blocklist',
      '--disable-background-networking',
      '--enable-unsafe-swiftshader',
      '--no-first-run',
    ],
  });
  const page = await browser.newPage({
    viewport: { width: 1440, height: 864 },
    offline: true,
    acceptDownloads: true,
  });
  page.setDefaultTimeout(20000);
  page.on('pageerror', (e) => {
    errors.push(e.message);
    console.error(e.stack.slice(0, 650));
  });
  page.on('console', (e) => {
    if (e.type() === 'error') {
      errors.push(e.text());
      console.error(e.text().slice(0, 1300));
    }
  });
  page.on('request', (r) => {
    if (/^(http|ws)/.test(r.url())) network.push(r.url().slice(0, 100));
  });
  const state = () => page.evaluate(() => Lab701.scene);
  const snap = async () => (await state()).state;
  const open = async (f) => {
    await page.goto(pathToFileURL(f).href, { waitUntil: 'domcontentloaded' });
    try {
      await page.waitForFunction(() => window.Lab701?.scene.ready, null, { timeout: 45000 });
    } catch (err) {
      console.error(await page.locator('#status').innerText());
      throw err;
    }
    const v = await state();
    console.log('Ready', v.units, v.gl, v.tracks, v.state.sand.length);
  };
  const press = (key) => page.keyboard.press(key),
    click = (sel) => page.locator(sel).click();
  const shot = async (name) => {
    await page.waitForTimeout(360);
    await page.screenshot({ path: path.join(out, name + '.png') });
  };
  await open(file);
  if (mode === 'preview') {
    await shot('entry');
    await press('k');
    await shot('library');
    await press('b');
    await click('#locateTray');
    await shot('sand');
    await press('3');
    await shot('rig');
    await press('1');
    await press('i');
    await shot('inventory');
    await press('2');
    await shot('desks');
    await press('6');
    await shot('door');
    await press('1');
    await press('k');
    await page.locator('#file').setInputFiles(path.join(root, 'examples', '机械臂实验区.json'));
    await page.waitForFunction(() => document.querySelector('#favorite').innerText.includes('应用布局'));
    await page.waitForTimeout(3400);
    await shot('library-example');
    await click('#favorite');
    await press('b');
    await click('#locateTray');
    await page.waitForTimeout(3800);
    await shot('sand-shared');
    await open(file);
  }
  const same = (a, b) => {
    assert.equal(a.scene, b.scene);
    for (const key of ['inventory', 'sand', 'units']) {
      assert.equal(a[key].length, b[key].length, key);
      a[key].forEach((n, i) =>
        assert(Math.abs(n - b[key][i]) < 0.00001, key + '[' + i + ']: ' + n + ' vs ' + b[key][i])
      );
    }
  };
  const readJSON = (f) => JSON.parse(fs.readFileSync(f, 'utf8').replace(/^\uFEFF/, ''));
  const example = path.join(root, 'examples', '机械臂实验区.json');
  const start = await snap();
  same(start, readJSON(path.join(root, 'examples', '矩形沙盘.json')));
  const upload = async (f) => {
    await page.locator('#file').setInputFiles(f);
    await page.waitForFunction(() => document.querySelector('#favorite').innerText.includes('应用布局'));
  };
  const save = async (btn, name) => {
    const download = page.waitForEvent('download', { timeout: 28000 });
    await click(btn);
    const target = path.join(out, name);
    await (await download).saveAs(target);
    return target;
  };
  if (mode === 'legacy') {
    const input = path.resolve(process.argv[3]);
    const s = readJSON(input);
    assert.equal(s.id, '701-web-v1');
    await press('k');
    await upload(input);
    same(await snap(), start);
    await click('#favorite');
    const result = await snap();
    for (const [k, x, y, z, angle, parent] of s.objects) {
      const expected = [x * 100, z * 100, y * 100, (angle * 180) / Math.PI, parent];
      expected.forEach((n, i) => assert(Math.abs(result.units[k * 5 + i] - n) < 1e-5, 'legacy ' + k));
    }
    s.arms.flat().forEach((n, i) => assert(Math.abs(result.units[750 + i] - 100 * n) < 1e-5));
    assert.equal(result.scene, '701-inventory-1');
    await press('k');
    const f = await save('#exportPos', 'upgraded.json');
    same(readJSON(f), result);
    console.log('Converted legacy web layout', s.objects.length, result.units.slice(-4));
  }
  if (['exchange', 'all', 'return'].includes(mode)) {
    const pathIn = mode === 'return' ? path.resolve(process.argv[3]) : example;
    const source = readJSON(pathIn);
    if (mode === 'return') same(source, readJSON(path.join(out, 'web-export.json')));
    await press('k');
    await upload(pathIn);
    same(await snap(), start);
    await click('#favorite');
    same(await snap(), source);
    await press('Control+z');
    same(await snap(), start);
    await press('Control+y');
    same(await snap(), source);
    console.log('Native import, preview, apply, undo & redo OK');
    if (mode !== 'return') {
      await press('i');
      await click('#invBody [data-do=swap19]');
      assert(!(await snap()).inventory.includes(19));
      await press('3');
      await press('ArrowRight');
      await press('ArrowUp');
      await page.waitForTimeout(350);
      await click('#outer');
      await press('ArrowLeft');
      await press('ArrowDown');
      await page.waitForTimeout(350);
      await press('b');
      await page.locator('#value2').fill('82.5');
      await press('Enter');
      const current = await snap();
      assert.equal(current.sand[0], 82.5);
      assert.deepEqual(current.units.slice(-4), [238, -16, 368, 6]);
      await press('k');
      const web = await save('#exportPos', 'web-export.json');
      same(readJSON(web), current);
      console.log('Web JSON OK', current.sand[0], current.units.slice(-4), current.inventory);
      await click('#favorite');
      await page.locator('#title').fill('回环测试');
      await click('#nameForm [type=submit]');
      await click('#refresh');
      assert((await page.innerText('#favorites')).includes('回环测试'));
      await click('#favorites button[data-do="0"]:first-child');
      await shot('preview');
      const copy = await save('#exportWeb', 'copy.html');
      await open(copy);
      same(await snap(), current);
      assert(!(await page.content()).includes('回环测试'), 'private favorites leaked into shared file');
      console.log('Reopen HTML with edited layout OK');
      await shot('shared');
      await open(file);
    }
  }
  if (['all', 'actions', 'drag'].includes(mode)) {
    const op = (id, key) => click('#' + id + ' [data-do="' + key + '"]');
    const mouseDrag = async (x, y, dx, dy) => {
      await page.mouse.move(x, y);
      await page.mouse.down();
      await page.mouse.move(x + dx, y + dy, { steps: 4 });
      await page.mouse.up();
    };
    const locate = async (id) => {
      await click('#browse');
      await click('#items [data-key="' + id + '"]');
      assert.equal((await state()).selected, id);
    };
    const dragUnit = async (id) => {
      await locate(id);
      const p = await page.evaluate((k) => {
        let cx = Math.round(innerWidth / 2),
          cy = Math.round(innerHeight / 2);
        for (let d = 0; d < 352; d += 16)
          for (let i = -d; i <= d; i += 16) {
            for (let [x, y] of [
              [cx + i, cy + d],
              [cx + i, cy - d],
              [cx + d, cy + i],
              [cx - d, cy + i],
            ]) {
              if (y > 90 && y < innerHeight - 151 && Lab701.pickAt(x, y) === k) return [x, y];
            }
          }
      }, id);
      assert(p, 'No visible grab point for ' + id);
      const a = await snap(),
        pos = (s) => s.units.slice(5 * id, 5 * id + 3);
      for (const [dx, dy] of [
        [27, 12],
        [-25, 0],
        [0, -32],
      ]) {
        await mouseDrag(...p, dx, dy);
        let b = await snap();
        if (pos(a).some((v, i) => Math.abs(v - pos(b)[i]) > 0.00001)) {
          console.log('Dragged', id, pos(a), pos(b));
          await press('Control+z');
          same(await snap(), a);
          return;
        }
      }
      throw Error('Drag failed: ' + id + ' ' + p);
    };
    if (mode !== 'actions') {
      await press('3');
      const armPoint = async () =>
        page.evaluate(() => {
          for (let y = 340; y < 690; y += 12)
            for (let x = 430; x < 950; x += 12) if (Lab701.pickAt(x, y) === 55) return [x, y];
        });
      let p = await armPoint();
      assert(p, 'visible inner arm');
      await mouseDrag(...p, 48, 3);
      assert.notEqual((await snap()).units[750], 0);
      p = await armPoint();
      assert(p, 'arm remains visible while following');
      await page.keyboard.down('Shift');
      await mouseDrag(...p, 0, 28);
      await page.keyboard.up('Shift');
      assert((await snap()).units[751] < 0);
      await press('r');
      same(await snap(), start);
      await click('#outer');
      for (const s of ['#dist', '#lift']) {
        const b = await page.locator(s).boundingBox();
        await page.mouse.click(b.x + b.width * 0.78, b.y + b.height * 0.5);
      }
      assert((await snap()).units[752] > 10);
      assert.notEqual((await snap()).units[753], 0);
      await press('r');
      same(await snap(), start);
      console.log('Arm dragging, Shift lift, platform sliders OK');
      await dragUnit(19);
      await press('v');
      for (const k of [103, 26, 60, 51, 69, 145]) await dragUnit(k);
      await press('v');
      await press('1');
    }
    if (mode !== 'drag') {
      await press('m');
      await op('storageBody', 'area1');
      await op('storageBody', 'out60');
      assert.equal((await state()).selected, 60);
      assert.notDeepEqual(await snap(), start);
      await press('r');
      same(await snap(), start);
      await locate(26);
      await press('t');
      const packed = await snap();
      assert(packed.inventory.includes(26) && packed.inventory.includes(-103));
      assert(await page.locator('#inventory').isHidden(), 'T does not open the left panel');
      assert.equal(await page.innerText('#stashLabel'), '展开');
      await press('F5');
      await click('#stashBtn');
      await op('invBody', 'in');
      await op('invBody', 'swap26');
      assert.equal((await snap()).inventory.length, 0);
      await press('F9');
      same(await snap(), packed);
      await press('Control+z');
      assert.equal((await snap()).inventory.length, 0);
      await press('1');
      await press('i');
      await op('invBody', 'scene');
      await op('invBody', 'cat1');
      await op('invBody', 'next');
      await click('#foldInventory');
      const beforeDesks = await snap();
      for (const id of [23, 15]) {
        await locate(id);
        await press('t');
        assert(await page.locator('#inventory').isHidden());
        assert((await snap()).inventory.includes(id));
        assert(await page.evaluate(() => document.elementFromPoint(155, 305).id === 'view'));
      }
      assert((await snap()).inventory.includes(-101));
      assert.equal(+(await page.innerText('#badge')), (await snap()).inventory.length);
      await press('1');
      await shot('folded');
      await press('i');
      assert(await page.locator('#invBody [data-do=scene].active').isVisible());
      assert(await page.locator('#invBody [data-do=cat1].active').isVisible());
      assert((await page.innerText('#invBody .pager')).includes('2 /'));
      await shot('reopened');
      await press('Control+z');
      await press('Control+z');
      same(await snap(), beforeDesks);
      await press('i');
      assert(await page.locator('#inventory').isHidden());
      await click('#stashBtn');
      await op('invBody', 'scene');
      console.log('Silent consecutive packing, unobstructed left view, resume category & page OK');
      await op('invBody', 'batch');
      assert.equal((await state()).visible.length, 0);
      assert.equal((await snap()).inventory.length, 78);
      await op('invBody', 'batch');
      console.log('Returned 78, remaining:', (await snap()).inventory);
      assert.equal((await state()).visible.length, 78);
      await press('Control+z');
      assert.equal((await state()).visible.length, 0);
      await press('Control+z');
      assert.equal((await state()).visible.length, 78);
      console.log('Group storage, retrieval, batch, F5/F9 OK');
      await press('1');
      await press('b');
      await click('#removeTray');
      assert.deepEqual((await snap()).sand, []);
      await click('#addTray');
      await click('#locateTray');
      for (const shape of [1, 3, 2, 0]) {
        await op('presets', shape);
        const n = (await snap()).sand.length;
        assert(shape === 1 ? n > 15 : n === (shape === 0 ? 11 : 15));
      }
      await click('#finish');
      assert.equal((await snap()).sand[2], 1);
      await click('#zoomPlan');
      await shot('large');
      const grab = async (tag) => {
        const b = await page.locator(tag).boundingBox();
        return [b.x + b.width * 0.5, b.y + b.height * 0.5];
      };
      await mouseDrag(...(await grab('#plan [data-insert="0"]')), 0, 32);
      assert.equal((await snap()).sand.length, 13);
      await click('#delPt');
      assert.equal((await snap()).sand.length, 11);
      const before = await snap();
      await mouseDrag(...(await grab('#plan [data-point="0"]')), 35, 33);
      assert.notDeepEqual((await snap()).sand, before.sand);
      await click('#finishPlan');
      await press('t');
      assert((await snap()).inventory.includes(145));
      await press('b');
      await click('#addTray');
      assert(!(await snap()).inventory.includes(145));
      console.log('Presets, material, polygon drag, insert, delete, store & return OK');
      await press('1');
      await press('k');
      const saved = await snap();
      for (const invalid of [
        '{',
        '{"scene":"unknown"}',
        JSON.stringify({ ...saved, inventory: [26, 26] }),
        JSON.stringify({ ...saved, sand: [76, 15, 0, 0, 0, 0, 0, 1, 2] }),
        '['.repeat(135000),
      ]) {
        await page.evaluate(() => (document.querySelector('#toast').textContent = ''));
        await page.locator('#file').setInputFiles({
          name: 'bad.json',
          mimeType: 'application/json',
          buffer: Buffer.from(invalid),
        });
        await page.waitForFunction(() => document.querySelector('#toast').innerText.includes('无效'));
        same(await snap(), saved);
      }
      console.log('Invalid files rejected, scene intact');
    }
  }
  if (['all', 'actions', 'trace'].includes(mode)) {
    await press('1');
    await press('p');
    await page.waitForFunction(() => Lab701.scene.traceSamples === 24, null, { timeout: 60000 });
    await shot('trace');
    await press('2');
    assert.equal((await state()).traceSamples, 0);
    const eye = (await state()).eye;
    await page.keyboard.down('w');
    try {
      // Software rendering can take longer than a short key press to draw the next frame.
      await page.waitForFunction(
        (start) => Lab701.scene.eye.some((value, axis) => value !== start[axis]),
        eye
      );
    } finally {
      await page.keyboard.up('w');
    }
    assert.notDeepEqual((await state()).eye, eye);
    await page.setViewportSize({ width: 1280, height: 720 });
    await press('1');
    await press('b');
    await shot('laptop');
    assert(
      await page.locator('#decor').evaluate((e) => e.clientHeight === e.scrollHeight),
      '720p decor panel fits'
    );
    await press('F1');
    await click('#terms summary');
    assert((await page.innerText('#terms')).includes('非商业使用与源码共享'));
    console.log('Static ray tracing, live camera controls, license and 720p panel OK');
  }

  assert.deepEqual(errors, []);
  assert.deepEqual(network, []);
  console.log('Offline OK. No network requests or page errors.');
})()
  .catch((e) => {
    console.error(e.stack?.slice(0, 1400));
    process.exitCode = 1;
  })
  .finally(() => browser?.close());
