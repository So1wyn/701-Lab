// Capture the untouched document once so that each exported copy can be exported again.
const seedMarkup = $('seed').outerHTML,
  sourcePage = '<!doctype html>\n' + document.documentElement.outerHTML;
const icons = {
  star: 'M12 2 15 8.4 22 9.5 17 14.4 18.2 21.5 12 18.1 5.8 21.5 7 14.4 2 9.5 9 8.4Z',
  cabinet: 'M4 2h16v20H4ZM4 12h16M10 6h4M10 16h4',
  box: 'M2 4h20v4H2ZM4 8v13h16V8M10 12h4',
  edit: 'M12 4H3v17h17v-9M3 13h4m5 8v-5M9 11l10-9 3 3-10 9-4 1Z',
  flask: 'M9 2h6m-5 0v8L3 21h18L14 10V2M7 15h10',
  cube: 'M3 7 12 2l9 5v10l-9 5-9-5ZM3 7l9 5 9-5m-9 5v10M7.5 4.5l9 5v4',
  list: 'M9 5h12M9 12h12M9 19h12M3 5h1M3 12h1M3 19h1',
  arm: 'M2 3h20M7 3v4h10V3M10 7v6h4V7M7 16l5-3 5 3m-10 0-1 3 3 3m8-6 1 3-3 3',
  undo: 'M3 10h11a6 6 0 0 1 0 12h-3M8 5l-5 5 5 5',
  redo: 'M21 10H10a6 6 0 0 0 0 12h3M16 5l5 5-5 5',
  save: 'M4 3h12l5 5v13H3V3ZM8 3v6h8V3M7 21v-8h10v8',
  help: 'M22 12a10 10 0 1 1-20 0 10 10 0 1 1 20 0ZM9 9a3 3 0 1 1 5 2.3C13 12 12 12 12 14m0 3h.01',
  full: 'M3 9V3h6m6 0h6v6M3 15v6h6m6 0h6v-6',
  eye: 'M2 12c5-9 15-9 20 0-5 9-15 9-20 0ZM15 12a3 3 0 1 1-6 0 3 3 0 1 1 6 0Z',
  move: 'M2 12h20M12 2v20M9 5l3-3 3 3M9 19l3 3 3-3M5 9l-3 3 3 3M19 9l3 3-3 3',
  look: 'M5 8a7 7 0 0 1 14 0v8a7 7 0 1 1-14 0ZM12 2v6m-7 1h14',
  ccw: 'M3 5v6h6M3 11a9 9 0 1 1 2 7',
  cw: 'M21 5v6h-6m6 0a9 9 0 1 0-2 7',
  close: 'm6 6 12 12M18 6 6 18',
  focus: 'M4 9V4h5m6 0h5v5m0 6v5h-5M4 15v5h5M15 12a3 3 0 1 1-6 0 3 3 0 1 1 6 0Z',
  reset: 'M3 9h6M3 9V3m0 6a9 9 0 1 1 1 8m8-10v5l3 2',
  track: 'M8 4h8a8 8 0 0 1 0 16H8A8 8 0 0 1 8 4Zm1 4h6a4 4 0 0 1 0 8H9a4 4 0 0 1 0-8Z',
  camera: 'M3 7h4l2-3h6l2 3h4v13H3ZM16 13a4 4 0 1 1-8 0 4 4 0 1 1 8 0Z',
  upload: 'M12 16V3m-5 5 5-5 5 5M3 15v6h18v-6',
  download: 'M12 3v13m-5-5 5 5 5-5M3 15v6h18v-6',
  chair: 'M6 11V3h12v8M4 12h16v4H4ZM6 16v5m12-5v5',
  desk: 'M2 7h20v4H2ZM4 11v10m16-10v10M4 15h16',
  screen: 'M3 4h18v13H3ZM12 17v4M8 21h8',
  tower: 'M6 2h12v20H6Zm3 4h6m-6 4h6m-3 8h.01',
  chevron: 'M10 6l6 6-6 6',
};
const svg = (name) =>
  '<svg class="icon ' +
  name +
  '" viewBox="0 0 24 24" aria-hidden="true"><path d="' +
  icons[name] +
  '"/></svg>';
for (let el of $$('[data-i]')) el.outerHTML = svg(el.dataset.i);
const iconFor = (k) =>
  ({
    Desk: 'desk',
    Chair: 'chair',
    Surface: 'screen',
    Panel: 'screen',
    Rig: 'arm',
    Tower: 'tower',
    Cabinet: 'cabinet',
    Prop: 'cube',
    Shelf: 'box',
    Sand: 'flask',
  })[byId[k].type];
const guide = $('guide'),
  ctx = guide.getContext('2d'),
  keys = new Set(),
  joystick = new V2(),
  touches = new Map();
const seed = validated(JSON.parse($('seed').textContent) || original),
  localKey = '701-layout-v1:' + location.pathname;
let clean = false,
  panel = '',
  drag = null,
  pinch = 0,
  aim = null,
  mouse = null,
  lastHover = 0,
  endEdit,
  timeout,
  lastTime;
function toast(msg, ms = 2000) {
  clearTimeout(timeout);
  $('toast').textContent = msg;
  $('toast').hidden = false;
  timeout = setTimeout(() => ($('toast').hidden = true), ms);
}
function readouts() {
  if (!selected) return;
  if (isRig(selected)) {
    const r = selected - 55,
      { d, h } = poses[r];
    $('dist').value = d;
    $('lift').value = h * 100;
    $('distOut').textContent = d.toFixed(2) + ' m';
    $('liftOut').textContent = (h > 0.0001 ? '+' : '') + (h * 100).toFixed(1) + ' cm';
  } else {
    const n = layout[selected];
    $('rotValue').textContent = Math.round(n.a / rad) + '°';
    $('selNote').textContent =
      (n.parent > 0
        ? '随 ' + byId[n.parent].name + ' 移动'
        : byId[selected].type === 'Desk'
          ? '桌面设备随桌移动'
          : '拖动摆放') + ' · 方向键微调';
  }
}
function active(id, a) {
  $(id).classList.toggle('active', !!a);
  $(id).setAttribute('aria-pressed', !!a);
}
function navState() {
  $$('#nav button').forEach((b, i) => {
    b.classList.toggle('active', i === viewId);
    if (i === viewId) b.setAttribute('aria-current', 'location');
    else b.removeAttribute('aria-current');
  });
}
function updateUI() {
  let arm = isRig(selected),
    obj = selected && !arm;
  document.body.classList.toggle('hasRig', arm);
  document.body.classList.toggle('hasObj', !!obj);
  $('actions').hidden = !obj;
  $('rigControls').hidden = !arm;
  $('tips').hidden = !!selected || !$('tipsEnabled').checked;
  if (obj) {
    $('selName').textContent = byId[selected].name;
    $('actIcon').innerHTML = svg(iconFor(selected));
  }
  if (arm) {
    const r = selected - 55;
    $('dist').max = tracks[r].length;
    $('lift').min = bounds[r][0] * 100;
    $('lift').max = bounds[r][1] * 100;
    active('inner', !r);
    active('outer', r);
    active('follow', autoFollow);
    active('line', showLine);
  }
  if (arm) $('rigName').textContent = byId[selected].name;
  refreshPanels();
  $('undo').disabled = !undo.length;
  $('redo').disabled = !redo.length;
  for (let b of $$('[data-q]')) b.classList.toggle('active', quality === b.dataset.q);
  for (let b of $$('[data-key]')) b.classList.toggle('active', Number(b.dataset.key) === selected);
  readouts();
  navState();
  dirty = true;
}
function openPanel(id = '') {
  if (id !== 'list' && document.activeElement === $('search')) $('search').blur();
  if (panel === 'inventory' && id !== panel) inventoryFolded = true;
  if (id === 'inventory') inventoryFolded = false;
  panel = id;
  if (id !== 'decor') {
    largePlan = false;
    document.body.classList.remove('big');
  }
  if (id === 'decor') {
    if (visible(TRAY)) selected = TRAY;
    else if (isRig(selected)) selected = 0;
    autoFollow = false;
  }
  if (id === 'storage') area = Math.max(0, storageCategory(selected));
  if (id === 'savePanel') {
    preview = null;
    libraryPage = 0;
    readLibrary();
  }
  for (let [key, button] of [
    ['decor', 'design'],
    ['storage', 'storageBtn'],
    ['inventory', 'stashBtn'],
    ['list', 'browse'],
    ['savePanel', 'save'],
    ['helpPanel', 'help'],
  ]) {
    $(key).hidden = panel !== key;
    active(button, panel === key);
  }
  if (id === 'list') {
    $('search').value = '';
    objectList();
    if (!coarse) $('search').focus();
  }
  if (id) keys.clear();
  unhover();
  updateUI();
}
function togglePanel(id) {
  if (clean) toggleHUD();
  openPanel(panel === id ? '' : id);
}
function toggleHUD() {
  clean = !clean;
  openPanel();
  $('hud').hidden = clean;
  $('showUI').hidden = !clean;
  if (clean) {
    select(0);
    $('toast').hidden = true;
  }
  dirty = true;
}
function unhover() {
  if (hover) {
    hover = 0;
    dirty = true;
  }
  $('hover').hidden = true;
  canvas.style.cursor = 'grab';
  mouse = null;
}
function select(k, follow = false, keep = false) {
  if (k && !visible(k)) {
    showInventory(true);
    toast('该物件已收纳，请先取回');
    return;
  }
  if (!keep) openPanel();
  selected = k;
  autoFollow = follow && isRig(k);
  aim = null;
  updateUI();
  if (autoFollow) followArm();
}
function look(dir) {
  dir.normalize();
  yaw = Math.atan2(-dir.x, -dir.z);
  pitch = clamp(Math.asin(dir.y), -1.55, 1.55);
  dirty = true;
}
function portrait(angle) {
  return Math.min(
    87,
    angle * Math.max(1, Math.min(1.48, 1.18 / Math.max(0.55, innerWidth / innerHeight)))
  );
}
function manual() {
  stopTrace();
  if (viewId !== -1) {
    viewId = -1;
    navState();
  }
  if (autoFollow) {
    autoFollow = false;
    active('follow', false);
  }
  aim = null;
  dirty = true;
}
function followArm() {
  const r = selected - 55,
    target = rigAt(r).p,
    dir = new V(0.0184 - target.x, 0, 4.7713 - target.z).normalize();
  // Frame the full tool including its lowest tip above the two rows of controls.
  const low = (r ? 1.54 : 1.395) + poses[r].h,
    high = 2.55;
  const hudTop = $('rigControls').getBoundingClientRect().top || innerHeight - 202;
  const top = Math.min(0.14, 60 / innerHeight),
    bottom = clamp((hudTop - 17) / innerHeight, 0.56, 0.9);
  const distance = 2.31;
  target.y = (high + low) * 0.5;
  eye.copy(target).addScaledVector(dir, distance);
  eye.y = clamp(target.y - 0.05, 1.6, 1.76);
  look(target.sub(eye));
  let a = Math.atan2(high - eye.y, distance - 0.14),
    b = Math.atan2(low - eye.y, distance - 0.235);
  const m = Math.max(
    Math.tan(portrait(52) * 0.5 * rad),
    (Math.tan(0.5 * (a - b)) * 1.045) / (bottom - top)
  );
  fov = (2 * Math.atan(m)) / rad;
  pitch = 0.5 * (a + b + Math.atan((2 * bottom - 1) * m) - Math.atan((1 - 2 * top) * m));
}
function station(i) {
  stopTrace();
  if (i === 2 && !visible(55)) {
    showInventory(true);
    toast('请先取回机械臂');
    return;
  }
  const s = spots[i];
  viewId = i;
  eye.fromArray(s.p);
  look(point(s.f));
  fov = portrait([57.72, 56.75, 38.5, 47.5, 48, 57][i]);
  if (i === 2) select(55, true);
  else select(0);
  const b = $('nav').querySelectorAll('button')[i];
  if (b) b.scrollIntoView({ block: 'nearest', inline: 'nearest' });
}
function focusObject(k) {
  if (!visible(k)) return;
  if (k === TRAY) {
    focusTray();
    return;
  }
  if (isRig(k)) {
    viewId = 2;
    select(k, true);
    return;
  }
  select(k);
  manual();
  const [center, half] = pivots[k];
  let target = point(center).applyMatrix4(parts[k].matrix),
    dir = new V(0.2 - target.x, 0, 4.86 - target.z).normalize();
  const { type } = byId[k],
    onDesk = ['Surface', 'Panel'].includes(type);
  let range = type === 'Desk' ? 2.17 : type === 'Chair' ? 1.68 : onDesk ? 1.22 : 1.32;
  if (Math.abs(target.x) > 3.42) dir.set(-Math.sign(target.x), 0, 0);
  else if (target.z > 6.14 || target.z < 3.28) dir.set(0, 0, target.z > 6 ? -1 : 1);
  if (type === 'Desk') target = layout[k].p.clone();
  const height = onDesk ? 0.45 : type === 'Tower' ? 0.22 : type === 'Chair' ? 0.91 : 0.82;
  let best = null;
  for (let angle of [0, 0.19, -0.19, 0.37, -0.37, 0.68, -0.68, 1, -1, 1.6, -1.6, 2.3, -2.3, 3.14]) {
    for (let ratio of [1, 1.21, 0.84]) {
      const p = target.clone().addScaledVector(turn(dir, angle), range * ratio);
      p.y += height * ratio;
      if (!vacant(p.x, p.y, p.z)) continue;
      if (!best) best = p;
      eye.copy(p);
      look(target.clone().sub(eye));
      if (pick(innerWidth / 2, innerHeight / 2)?.id === k) {
        best = p;
        break;
      }
    }
    if (best && pick(innerWidth / 2, innerHeight / 2)?.id === k) break;
  }
  if (best) eye.copy(best);
  look(target.sub(eye));
  fov = portrait(51);
  dirty = true;
}
function objectList() {
  const text = $('search').value.trim().toLowerCase(),
    groups = [
      ['吊轨系统', ['Rig']],
      ['桌台', ['Desk']],
      ['座椅', ['Chair']],
      ['电脑及外设', ['Surface', 'Tower', 'Panel']],
      ['柜箱与器材', ['Cabinet', 'Prop', 'Shelf']],
      ['实验', ['Sand']],
    ];
  let s = '';
  for (let [label, types] of groups) {
    let list = units.filter(
      (o) => visible(o.k) && types.includes(o.type) && (label + o.name).toLowerCase().includes(text)
    );
    if (!list.length) continue;
    s += '<h3>' + label + ' · ' + list.length + '</h3>';
    for (let o of list)
      s +=
        '<button data-key="' +
        o.k +
        '" class="' +
        (o.k === selected ? 'active' : '') +
        '">' +
        svg(iconFor(o.k)) +
        o.name +
        svg('chevron') +
        '</button>';
  }
  $('items').innerHTML = s || '<div class="empty">没有匹配的物件</div>';
  $('items').scrollTop = 0;
  for (let btn of $$('[data-key]')) btn.onclick = () => focusObject(Number(btn.dataset.key));
}

function screen(p) {
  const q = p.clone().project(cam);
  return q.z > 1 || q.z < -1
    ? null
    : new V2((q.x * 0.5 + 0.5) * innerWidth, (0.5 - q.y * 0.5) * innerHeight);
}
function overlay() {
  const w = innerWidth,
    h = innerHeight,
    ratio = Math.min(devicePixelRatio || 1, 1.5);
  if (guide.width !== Math.round(w * ratio) || guide.height !== Math.round(h * ratio)) {
    guide.width = Math.round(w * ratio);
    guide.height = Math.round(h * ratio);
    ctx.setTransform(ratio, 0, 0, ratio, 0, 0);
  }
  ctx.clearRect(0, 0, w, h);
  if (clean) return;
  if (selected && parts[selected]) {
    const box = parts[selected].geometry.boundingBox.clone().applyMatrix4(parts[selected].matrix);
    if (isRig(selected)) {
      const m = parts[selected === 55 ? 124 : 134];
      box.union(m.geometry.boundingBox.clone().applyMatrix4(m.matrix));
    }
    const b = new T.Box2();
    for (let i = 0; i < 8; i++) {
      let p = screen(
        new V(
          i & 1 ? box.max.x : box.min.x,
          i & 2 ? box.max.y : box.min.y,
          i & 4 ? box.max.z : box.min.z
        )
      );
      if (p) b.expandByPoint(p);
    }
    if (!b.isEmpty() && b.max.x - b.min.x < w * 1.4) {
      b.expandByScalar(5);
      ctx.beginPath();
      for (let x of [1, -1])
        for (let y of [1, -1]) {
          const a = x === 1 ? b.min.x : b.max.x,
            c = y === 1 ? b.min.y : b.max.y;
          ctx.moveTo(a + 14 * x, c);
          ctx.lineTo(a, c);
          ctx.lineTo(a, c + 14 * y);
        }
      ctx.lineWidth = 4;
      ctx.strokeStyle = '#111827af';
      ctx.stroke();
      ctx.lineWidth = 2;
      ctx.strokeStyle = '#ffb24e';
      ctx.stroke();
    }
  }
  if (!isRig(selected) || !showLine) return;
  const r = selected - 55,
    track = tracks[r];
  let last = null;
  ctx.beginPath();
  for (const p of track.arr) {
    const q = screen(p.clone().add(new V(0, -0.031, 0)));
    if (q) {
      if (last) ctx.lineTo(q.x, q.y);
      else ctx.moveTo(q.x, q.y);
    }
    last = q;
  }
  ctx.setLineDash([7, 7]);
  ctx.strokeStyle = '#0b14299c';
  ctx.lineWidth = 3.5;
  ctx.stroke();
  ctx.lineWidth = 1.6;
  ctx.strokeStyle = '#95bbff';
  ctx.stroke();
  ctx.setLineDash([]);
  const p = screen(track.at(poses[r].d).add(new V(0, -0.031, 0)));
  if (p) {
    ctx.fillStyle = '#101d36';
    ctx.beginPath();
    ctx.arc(p.x, p.y, 5, 0, Math.PI * 2);
    ctx.fill();
    ctx.lineWidth = 2;
    ctx.stroke();
  }
}
function editFinish() {
  clearTimeout(endEdit);
  endEdit = setTimeout(commit, 290);
}
function adjust(a, b, rotation = 0) {
  if (!selected) return;
  begin();
  const r = selected - 55;
  if (isRig(selected)) {
    let p = poses[r];
    drive(r, p.d + a, p.h + b);
  } else if (!translateObject(selected, floorMotion(a, -b), rotation))
    toast('移动受限，可调整方向或在帮助中关闭碰撞检测', 1700);
  readouts();
  editFinish();
}
function startPointer(e) {
  if (!ready || e.button > 2) return;
  e.preventDefault();
  canvas.focus({ preventScroll: true });
  canvas.setPointerCapture(e.pointerId);
  if (panel && !['decor', 'inventory', 'savePanel'].includes(panel)) openPanel();
  unhover();
  aim = null;
  if (transaction) {
    clearTimeout(endEdit);
    commit();
  }
  const x = e.clientX,
    y = e.clientY;
  touches.set(e.pointerId, new V2(x, y));
  if (touches.size > 1) {
    if (drag?.k) commit();
    drag = null;
    const [a, b] = touches.values();
    pinch = a.distanceTo(b);
    return;
  }
  let hit = e.button === 0 && !clean ? pick(x, y) : null;
  const k = hit?.id || 0;
  if (k) {
    if (selected !== k)
      select(k, false, ['decor', 'inventory', 'savePanel'].includes(panel) && !isRig(k));
    begin();
    clearTimeout(endEdit);
  }
  drag = { k, x, y, startX: x, startY: y, id: e.pointerId, moved: false, button: e.button, hit };
  if (hit) {
    drag.dest = layout[k].p.clone();
    drag.start = hit.point;
    drag.depth = hit.distance;
    drag.planar = Math.abs(eye.y - hit.point.y) > 0.18;
  }
  canvas.style.cursor = 'grabbing';
}
function moveArm(dx, dy, vertical) {
  const r = drag.k - 55,
    p = poses[r],
    track = tracks[r];
  const size = (2 * Math.tan(fov * 0.5 * rad) * drag.depth) / innerHeight;
  if (vertical) {
    drive(r, p.d, p.h - dy * size);
    return;
  }
  const ref = rigAt(r).p;
  ref.y = drag.start.y;
  const dir = track
    .at(p.d + 0.05)
    .sub(track.at(p.d - 0.05))
    .normalize();
  syncCamera();
  const a = screen(ref),
    b = screen(ref.clone().addScaledVector(dir, 0.1));
  let amount = dx * size;
  if (a && b) {
    const vec = b.sub(a),
      len = vec.length();
    if (len > 0.034 / size) amount = (0.1 * (dx * vec.x + dy * vec.y)) / (len * len);
    else if (Math.abs(dy) > Math.abs(dx))
      amount = dy * size * Math.sign(dir.dot(floorMotion(0, 1)) || 1);
  }
  if (Math.abs(amount) > 1e-6) drive(r, p.d + clamp(amount, -0.85, 0.85), p.h);
}
function pointerMove(e) {
  const x = e.clientX,
    y = e.clientY;
  if (touches.has(e.pointerId)) touches.get(e.pointerId).set(x, y);
  if (touches.size > 1) {
    const [a, b] = touches.values(),
      d = a.distanceTo(b);
    if (pinch > 2 && d > 2) {
      manual();
      fov = clamp((fov * pinch) / d, 23, 91);
    }
    pinch = d;
    return;
  }
  if (!drag) {
    if (e.pointerType === 'mouse' && ready && !clean && !panel) mouse = { x, y };
    return;
  }
  if (drag.id !== e.pointerId) return;
  if (!drag.moved && Math.hypot(x - drag.startX, y - drag.startY) < 2.3) return;
  let dx = x - drag.x,
    dy = y - drag.y;
  drag.moved = true;
  const k = drag.k;
  if (!k) {
    manual();
    let speed = (1.72 * Math.tan(fov * 0.5 * rad)) / innerHeight;
    yaw += speed * dx;
    pitch = clamp(pitch + dy * speed, -1.553, 1.553);
  } else if (isRig(k)) moveArm(dx, dy, e.shiftKey);
  else {
    let scale = (2 * Math.tan(fov * 0.5 * rad) * drag.depth) / innerHeight;
    let a = drag.planar ? onPlane(drag.x, drag.y, drag.start.y) : null,
      b = a && onPlane(x, y, drag.start.y);
    let delta = b ? b.sub(a) : floorMotion(dx * scale, dy * scale);
    delta.clampLength(0, Math.max(0.05, scale * 5 * Math.hypot(dx, dy)));
    if (byId[k].type === 'Surface') {
      drag.dest.add(delta);
      delta = drag.dest.clone().sub(layout[k].p);
    }
    let moved = translateObject(k, delta);
    canvas.style.cursor = moved ? 'grabbing' : 'not-allowed';
    readouts();
  }
  drag.x = x;
  drag.y = y;
}
function pointerEnd(e) {
  touches.delete(e.pointerId);
  if (!drag || e.pointerId !== drag.id) return;
  let end = drag;
  drag = null;
  unhover();
  if (end.k) {
    if (end.moved && transaction === JSON.stringify(snapshot()))
      toast('物件已到边界或被挡住，可换方向拖动', 1750);
    commit();
  } else if (!end.moved && !end.button) select(0, false, true);
}
function hoverAt(x, y) {
  let hit = pick(x, y),
    k = hit?.id || 0;
  if (k !== hover) {
    hover = k;
    dirty = true;
  }
  const badge = $('hover');
  badge.hidden = !hover || hover === selected;
  canvas.style.cursor = k ? 'move' : 'grab';
  if (!badge.hidden) {
    badge.textContent = byId[k].name;
    badge.style.left = Math.min(x + 16, innerWidth - badge.offsetWidth - 10) + 'px';
    badge.style.top = (y < 53 ? y + 18 : y - 39) + 'px';
  }
}
function onWheel(e) {
  e.preventDefault();
  if (drag || !ready) return;
  const sign = Math.sign(e.deltaY);
  if (selected && !e.ctrlKey) {
    if (isRig(selected)) adjust(0, -sign * 0.03);
    else adjust(0, 0, sign * (e.shiftKey ? 2 : 10) * rad);
  } else {
    manual();
    fov = clamp(fov * Math.exp(clamp(e.deltaY * (e.deltaMode ? 0.035 : 0.0012), -0.21, 0.21)), 23, 91);
  }
}
function keyDown(e) {
  if (!ready || $('naming').open || e.isComposing || planDrag || drag?.k) return;
  const key = e.key.toLowerCase();
  if (e.target.matches('input:not([type=range])') && key !== 'escape') return;
  if (key === 'escape' || key === 'backspace') {
    e.preventDefault();
    if (largePlan) {
      largePlan = false;
      renderDecor();
    } else if (panel === 'savePanel' && preview) {
      preview = null;
      renderLibrary();
    } else if (panel) openPanel();
    else if (clean) toggleHUD();
    else select(0);
    canvas.focus();
    return;
  }
  if (e.ctrlKey || e.metaKey) {
    if (['s', 'z', 'y', 'r'].includes(key)) {
      e.preventDefault();
      if (key === 's') saveLocal();
      else if (key === 'r') $('factory').click();
      else historyMove(key === 'y' || e.shiftKey);
      return;
    }
    if (
      ![
        'w',
        'a',
        's',
        'd',
        'q',
        'e',
        'arrowup',
        'arrowdown',
        'arrowright',
        'arrowleft',
        'control',
      ].includes(key)
    )
      return;
  }
  if (e.altKey) return;
  if (e.target.type === 'range' && key.startsWith('arrow')) return;
  if (['w', 'a', 's', 'd', 'e', 'q', 'shift', 'control'].includes(key)) {
    keys.add(key);
    return;
  }
  if (key.startsWith('arrow') && selected) {
    e.preventDefault();
    const d = e.shiftKey ? 0.05 : e.ctrlKey ? 0.0025 : 0.01;
    adjust({ arrowleft: -d, arrowright: d }[key] || 0, { arrowup: d, arrowdown: -d }[key] || 0);
    return;
  }
  if (e.repeat) return;
  if (/^[1-6]$/.test(key)) return station(+key - 1);
  if (['f1', 'f5', 'f9', 'tab', ' ', 'home'].includes(key)) e.preventDefault();
  if (key === 'tab') {
    const ids = available().filter(visible);
    if (ids.length) select(ids[(ids.indexOf(selected) + 1) % ids.length]);
    return;
  }
  if (key === 'home') return station(0);
  if (key === ' ') return select(selected === 55 ? 56 : 55);
  if (key === 't') {
    if (clean) toggleHUD();
    return inventoryAction([selected], false, true);
  }
  if (key === 'delete' && panel === 'decor') return editPointRemove();
  if (key === 'r') return resetSingle();
  if (key === 'g' && isRig(selected)) return $('follow').click();
  const action = {
    h: 'hide',
    f: 'full',
    b: 'design',
    m: 'storageBtn',
    i: 'stashBtn',
    k: 'save',
    p: 'trace',
    v: 'avoid',
    l: 'line',
    f1: 'help',
    '?': 'help',
    f5: 'saveHere',
    f9: 'recall',
  }[key];
  if (action) {
    if (clean && key !== 'h') toggleHUD();
    $(action).click();
  }
}
function control() {
  canvas.oncontextmenu = (e) => e.preventDefault();
  canvas.onpointerdown = startPointer;
  canvas.onpointermove = pointerMove;
  canvas.onpointerup = canvas.onpointercancel = canvas.onlostpointercapture = pointerEnd;
  canvas.onpointerleave = () => {
    if (!drag) unhover();
  };
  canvas.addEventListener('wheel', onWheel, { passive: false });
  canvas.ondblclick = (e) => {
    const hit = pick(e.clientX, e.clientY, true);
    if (!hit || hit.id || hit.point.y > 0.09) return;
    manual();
    aim = hit.point;
    aim.y = eye.y;
  };
  addEventListener('keydown', keyDown);
  addEventListener('keyup', (e) => keys.delete(e.key.toLowerCase()));
  addEventListener('blur', () => {
    keys.clear();
    joystick.set(0, 0);
    touches.clear();
    if (drag?.k) commit();
    drag = null;
    unhover();
  });
  addEventListener('resize', () => {
    resize();
    if (autoFollow) followArm();
  });
  const stick = $('stick'),
    dot = stick.firstElementChild;
  function joy(e) {
    let b = stick.getBoundingClientRect(),
      limit = b.width * 0.27;
    joystick
      .set(e.clientX - b.left - b.width / 2, e.clientY - b.top - b.height / 2)
      .divideScalar(limit)
      .clampLength(0, 1);
    dot.style.transform = 'translate(' + joystick.x * limit + 'px,' + joystick.y * limit + 'px)';
  }
  stick.onpointerdown = (e) => {
    stick.setPointerCapture(e.pointerId);
    joy(e);
  };
  stick.onpointermove = (e) => {
    if (stick.hasPointerCapture(e.pointerId)) joy(e);
  };
  stick.onlostpointercapture = () => {
    joystick.set(0, 0);
    dot.style.transform = 'none';
  };
}
function tick(now) {
  let dt = Math.min(0.055, (now - (lastTime || now)) / 1000);
  lastTime = now;
  const key = (k) => Number(keys.has(k));
  const dx = key('d') - key('a') + joystick.x,
    dy = key('e') - key('q'),
    dz = key('s') - key('w') + joystick.y;
  if ((dx || dy || dz) && !drag?.k) {
    manual();
    unhover();
    const delta = floorMotion(dx, dz);
    delta.y = dy * 0.78;
    walk(
      delta.clampLength(0, 1).multiplyScalar(dt * (key('control') ? 0.28 : key('shift') ? 2.25 : 1.12))
    );
  } else if (aim) {
    let delta = aim.clone().sub(eye),
      prev = eye.clone();
    if (delta.length() < 0.12) aim = null;
    else {
      walk(delta.clampLength(0, dt * 1.83));
      if (eye.distanceToSquared(prev) < 1e-9) aim = null;
    }
  }
  if (mouse && now - lastHover > 54) {
    hoverAt(mouse.x, mouse.y);
    lastHover = now;
    mouse = null;
  }
  if (dirty) draw();
  else if (tracing) traceStep();
  requestAnimationFrame(tick);
}

async function fullscreen() {
  try {
    if (document.fullscreenElement) await document.exitFullscreen();
    else await document.documentElement.requestFullscreen();
  } catch {
    toast('可按 F11 进入全屏');
  }
}
function saveLocal() {
  try {
    localStorage.setItem(localKey, JSON.stringify(snapshot()));
    toast('已保存到此浏览器');
  } catch {
    toast('本地存储受限，请导出 HTML 或布局文件');
  }
}
function loadLayout(data, msg) {
  try {
    const s = validated(data);
    commit();
    selected = 0;
    transactionFor(() => restore(s));
    openPanel();
    toast(msg);
  } catch (e) {
    toast(e.message || '布局文件无效');
  }
}
function download(data, type, file) {
  const a = document.createElement('a'),
    url = URL.createObjectURL(new Blob([data], { type }));
  a.href = url;
  a.download = file;
  document.body.appendChild(a);
  a.click();
  a.remove();
  setTimeout(() => URL.revokeObjectURL(url), 30000);
  toast('已请求下载，请查看浏览器下载列表');
}
function exportWeb() {
  const node = $('seed').cloneNode(false);
  node.textContent = JSON.stringify(preview?.state || snapshot());
  download(
    sourcePage.replace(seedMarkup, () => node.outerHTML),
    'text/html;charset=utf-8',
    '701-Lab-Layout.html'
  );
}
function buttons() {
  const on = (id, fn) => {
    $(id).onclick = fn;
  };
  for (let [i, name] of labels.entries()) {
    let b = document.createElement('button');
    b.innerHTML =
      '<kbd>' + (i + 1) + '</kbd>' + ['全景', '计算工位', '机械臂', '工具台', '四屏工位', '器材门'][i];
    b.onclick = () => station(i);
    $('nav').appendChild(b);
  }
  on('browse', () => togglePanel('list'));
  on('save', () => togglePanel('savePanel'));
  on('help', () => togglePanel('helpPanel'));
  $('search').oninput = objectList;
  inventoryButtons();
  decorButtons();
  libraryButtons();
  on('trace', toggleTrace);
  on('undo', () => historyMove(false));
  on('redo', () => historyMove(true));
  on('hide', toggleHUD);
  on('showUI', toggleHUD);
  on('full', fullscreen);
  for (let b of $$('[data-close]')) b.onclick = () => select(0);
  for (let b of $$('[data-dismiss]')) b.onclick = () => openPanel();
  on('focus', () => focusObject(selected));
  on('reset', resetSingle);
  on('zero', resetSingle);
  on('leftTurn', () => adjust(0, 0, -10 * rad));
  on('rightTurn', () => adjust(0, 0, 10 * rad));
  on('inner', () => {
    viewId = 2;
    select(55, true);
  });
  on('outer', () => {
    viewId = 2;
    select(56, true);
  });
  on('line', () => {
    showLine = !showLine;
    updateUI();
  });
  on('follow', () => {
    autoFollow = !autoFollow;
    if (autoFollow) followArm();
    updateUI();
  });
  for (let id of ['dist', 'lift']) {
    let el = $(id);
    el.oninput = () => {
      if (!isRig(selected)) return;
      clearTimeout(endEdit);
      begin();
      let r = selected - 55,
        p = poses[r];
      if (id === 'dist') drive(r, +el.value, p.h, true);
      else drive(r, p.d, +el.value * 0.01, true);
    };
    el.onchange = () => {
      commit();
      if (el.matches(':focus') && !el.matches(':focus-visible')) el.blur();
    };
    el.onpointerup = () => el.blur();
  }
  on('saveHere', saveLocal);
  on('recall', () => {
    try {
      if (!localStorage.getItem(localKey)) return toast('没有快速存档 · 按 F5 保存');
      loadLayout(JSON.parse(localStorage.getItem(localKey)), '已读取上次保存的布局');
    } catch {
      toast('未找到有效的本机布局');
    }
  });
  on('restart', () => loadLayout(seed, '已恢复打开时的布局'));
  on('factory', () => loadLayout(original, '已恢复原始布局'));
  for (let b of $$('[data-q]'))
    b.onclick = () => {
      quality = b.dataset.q;
      resize();
      updateUI();
    };
  $('hit').onchange = changeCollision;
  $('tipsEnabled').onchange = updateUI;
}
function fail(err) {
  $('loading').hidden = false;
  $('progress').hidden = true;
  $('status').textContent =
    '场景未能打开，请使用新版 Edge 或 Chrome 并启用图形加速。' + (err?.message || '');
  console.error(err);
}
async function main() {
  try {
    initGL();
    const [raw, grid, pickData, faces, textures] = await Promise.all([
      inflate(DATA.mesh),
      inflate(DATA.room),
      inflate(DATA.picking),
      Promise.all(DATA.env.map(picture)),
      Promise.all(Object.entries(DATA.textures).map(async ([k, url]) => [k, await picture(url)])),
    ]);
    $('status').textContent = '正在准备材质与光影';
    await new Promise((r) => requestAnimationFrame(() => requestAnimationFrame(r)));
    envCube = new T.CubeTexture(faces);
    envCube.needsUpdate = true;
    room = new Uint32Array(grid);
    buildMesh(raw, textures);
    preparePick(pickData);
    buttons();
    restore(seed);
    station(0);
    control();
    draw();
    if (renderError) throw Error('图形着色器初始化失败');
    canvas.addEventListener('webglcontextlost', (e) => {
      e.preventDefault();
      ready = false;
      $('loading').hidden = false;
      $('status').textContent = '正在恢复图形设备';
    });
    canvas.addEventListener('webglcontextrestored', () => {
      touchChange();
      ready = true;
      $('loading').hidden = true;
    });
    $('loading').hidden = true;
    ready = true;
    requestAnimationFrame(tick);
  } catch (e) {
    fail(e);
  }
}
window.Lab701 = {
  get scene() {
    return {
      ready,
      selected,
      quality,
      viewId,
      eye: eye.toArray(),
      angles: [yaw, pitch, fov],
      units: mobileIds.length,
      visible: available().filter(visible),
      traceSamples: traceCount,
      tracks: tracks.map((t) => t.length),
      state: snapshot(),
      gl: renderer?.getContext().getParameter(7937),
    };
  },
  pickAt(x, y) {
    return pick(x, y)?.id || 0;
  },
  project(k) {
    const m = parts[k];
    if (!m || !m.visible) return null;
    syncCamera();
    return screen(point(pivots[k][0]).applyMatrix4(m.matrix))?.toArray();
  },
};
main();
