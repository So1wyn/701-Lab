// Transforms are absolute, derived from factory poses. All distances in metres, Y up.
const point = (a) => new V(...a),
  base = {},
  rigs = [55, 56],
  bounds = [
    [-0.44, 0.34],
    [-0.4, 0.21],
  ],
  pickers = [],
  unitList = nodes.map((u) => u.k);
const desks = nodes.filter((u) => u.type === 'Desk').map((u) => u.k),
  homeGrid = {};
for (const u of units) {
  u.p = point(u.p);
  u.h = point(u.h);
  base[u.k] = { p: u.p.clone(), a: 0, parent: u.parent };
}
const turn = (p, a) =>
  new V(p.x * Math.cos(a) - p.z * Math.sin(a), p.y, p.x * Math.sin(a) + p.z * Math.cos(a));
const angles = (a) => Math.atan2(Math.sin(a), Math.cos(a));
function lineAt(pts) {
  const arr = pts.map(point),
    ds = [0];
  arr.push(arr[0].clone());
  for (let i = 1; i < arr.length; i++) ds.push(ds[i - 1] + arr[i].distanceTo(arr[i - 1]));
  const length = ds[ds.length - 1];
  function sample(dist) {
    const d = wrap(dist, length);
    let a = 0,
      b = ds.length - 1;
    while (b > a + 1) {
      let m = (a + b) >> 1;
      if (ds[m] <= d) a = m;
      else b = m;
    }
    return arr[a].clone().lerp(arr[b], (d - ds[a]) / (ds[b] - ds[a]));
  }
  function nearest(p) {
    let best = Infinity,
      dist = 0;
    for (let j = 0; j < ds.length - 1; j++) {
      let a = arr[j],
        v = arr[j + 1].clone().sub(a),
        t = clamp(((p.x - a.x) * v.x + (p.z - a.z) * v.z) / (v.x * v.x + v.z * v.z), 0, 1);
      let d = Math.hypot(a.x + v.x * t - p.x, a.z + v.z * t - p.z);
      if (d < best) {
        best = d;
        dist = ds[j] + t * (ds[j + 1] - ds[j]);
      }
    }
    return dist;
  }
  return { length, arr, sample, nearest };
}
const tracks = rails.map((pts, r) => {
  const line = lineAt(pts),
    zero = line.nearest(base[55 + r].p);
  const at = (d) => line.sample(zero + d),
    heading = (d) => {
      const delta = at(d + 0.06).sub(at(d - 0.06));
      return Math.atan2(delta.z, delta.x);
    };
  return { ...line, zero, at, heading, origin: at(0), angle: heading(0) };
});
let layout = {},
  poses = [],
  undo = [],
  redo = [],
  transaction = null,
  autoFollow = false,
  showLine = true,
  collision = true,
  blink = 0;
function initial() {
  layout = Object.fromEntries(
    Object.entries(base).map(([id, b]) => [id, { p: b.p.clone(), a: 0, parent: b.parent }])
  );
  poses = [
    { d: 0, h: 0 },
    { d: 0, h: 0 },
  ];
}
initial();
// The interchange file follows UE room coordinates, centimetres, degrees, Z up.
// Internal transforms use metres and Y up. Mesh-only children travel with their parent.
const TRAY = 145,
  VERSION = '701-inventory-1';
let tray = null,
  stored = [],
  linked = new Set();
const visible = (id) => !!id && !stored.includes(idOf(id)) && (id !== TRAY || !!tray);
const available = () => mobileIds.filter((id) => id !== TRAY || tray);
const precise = (x) => Number(x.toFixed(8));
const emptyPose = () => [0, 0, 0, 0, -1];
function snapshot() {
  const rows = Array.from({ length: 150 }, emptyPose);
  for (const u of units) {
    const n = isRig(u.k) ? base[u.k] : layout[u.k],
      { x, y, z } = n.p;
    rows[u.k] = [precise(x * 100), precise(z * 100), precise(y * 100), precise(n.a / rad), n.parent];
  }
  return {
    scene: VERSION,
    units: rows.flat().concat(poses.flatMap(({ d, h }) => [precise(d * 100), precise(h * 100)])),
    sand: tray ? [tray.height, tray.depth, tray.finish, ...tray.ring.flat()] : [],
    inventory: stored.map((k) => (linked.has(k) ? -k : k)),
  };
}
const original = snapshot();
function validated(data) {
  const bad = () => {
    throw Error('布局无效或版本不兼容，已保留当前场景');
  };
  let s = data;
  if (s?.id === '701-web-v1') {
    if (!Array.isArray(s.objects) || !Array.isArray(s.arms) || s.arms.length !== 2) bad();
    const old = structuredClone(original);
    const ids = new Set();
    for (const row of s.objects) {
      if (!Array.isArray(row) || row.length !== 6 || !row.every(Number.isFinite)) bad();
      const [k, x, y, z, a, parent] = row;
      if (!mobileIds.includes(k) || ids.has(k) || k === TRAY || isRig(k)) bad();
      ids.add(k);
      old.units.splice(k * 5, 5, x * 100, z * 100, y * 100, a / rad, parent);
    }
    if (ids.size !== 37) bad();
    for (const { k, type, parent } of units)
      if (type === 'Child') {
        const a = old.units[parent * 5 + 3] * rad;
        const p = turn(base[k].p.clone().sub(base[parent].p), a);
        old.units.splice(
          k * 5,
          4,
          old.units[parent * 5] + p.x * 100,
          old.units[parent * 5 + 1] + p.z * 100,
          old.units[parent * 5 + 2] + p.y * 100,
          a / rad
        );
      }
    if (!s.arms.every((v) => Array.isArray(v) && v.length === 2 && v.every(Number.isFinite))) bad();
    old.units.splice(750, 4, ...s.arms.flat().map((x) => x * 100));
    s = old;
  }
  const legacy = s?.scene === '701-v14.2';
  if (![VERSION, '701-decor-1', '701-v14.2'].includes(s?.scene)) bad();
  const numbers = (a) => Array.isArray(a) && a.every((v) => Number.isFinite(v) && Math.abs(v) <= 3000);
  const a = s.units?.slice?.(),
    sand = legacy ? [] : s.sand,
    inv = s.scene === VERSION ? s.inventory : [];
  if (!numbers(a) || a.length !== 754 || !numbers(sand) || !numbers(inv) || inv.length > 78) bad();
  for (let k = 0; k < 150; k++) {
    const j = k * 5,
      t = byId[k]?.type;
    if (legacy && (['Prop', 'Shelf', 'Sand'].includes(t) || k === 85 || k === 89))
      a.splice(j, 5, ...original.units.slice(j, j + 5));
    const [x, z, y, , p] = a.slice(j, j + 5);
    if (mobileIds.includes(k) && (x < -550 || x > 625 || z < 120 || z > 890 || y < -5 || y > 400)) bad();
    if (
      !Number.isInteger(p) ||
      (p !== original.units[j + 4] &&
        !(t === 'Surface' && k !== 28 && desks.includes(p)) &&
        !(t === 'Shelf' && (p === -1 || (p >= 47 && p <= 54))))
    )
      bad();
  }
  const set = new Set(inv.map(Math.abs));
  if (set.size !== inv.length) bad();
  for (const i of inv) if (!mobileIds.includes(Math.abs(i)) || (i < 0 && !set.has(a[-i * 5 + 4]))) bad();
  for (const k of mobileIds) if (set.has(a[k * 5 + 4]) && !set.has(k)) bad();
  if (sand.length) {
    if (sand.length < 9 || sand.length > 99 || sand.length % 2 !== 1) bad();
    const t = readTray(sand);
    if (!usable(t) || !inRoom(t.ring.map((v) => worldPoint(v, a[725], a[726], a[728] * rad)))) bad();
    a[727] = 2.17;
  } else if (set.has(TRAY)) bad();
  for (let i = 0; i < 2; i++) {
    const j = 750 + 2 * i;
    a[j] = precise(wrap(a[j], tracks[i].length * 100));
    a[j + 1] = clamp(a[j + 1], bounds[i][0] * 100, bounds[i][1] * 100);
  }
  return { scene: VERSION, units: a, sand: sand.slice(), inventory: inv.slice() };
}
function readTray(a) {
  if (!a.length) return null;
  const ring = [];
  for (let i = 3; i < a.length; i += 2) ring.push([a[i], a[i + 1]]);
  return { height: a[0], depth: a[1], finish: a[2], ring };
}
function restore(s) {
  s = validated(s);
  const a = s.units;
  for (const u of units) {
    const j = u.k * 5;
    layout[u.k] = {
      p: new V(a[j] / 100, a[j + 2] / 100, a[j + 1] / 100),
      a: a[j + 3] * rad,
      parent: a[j + 4],
    };
  }
  poses = [0, 1].map((i) => ({ d: a[750 + i * 2] / 100, h: a[751 + i * 2] / 100 }));
  stored = s.inventory.map(Math.abs);
  linked = new Set(s.inventory.filter((k) => k < 0).map(Math.abs));
  tray = readTray(s.sand);
  vertexIndex = -1;
  autoFollow = false;
  apply();
  updateUI();
}
function begin() {
  if (!transaction) transaction = JSON.stringify(snapshot());
}
function commit() {
  if (transaction && transaction !== JSON.stringify(snapshot())) {
    undo.push(JSON.parse(transaction));
    if (undo.length > 80) undo.shift();
    redo = [];
  }
  transaction = null;
  updateUI();
}
function transactionFor(fn) {
  begin();
  fn();
  commit();
}
function historyMove(forward) {
  commit();
  const from = forward ? redo : undo;
  if (!from.length) return;
  (forward ? undo : redo).push(snapshot());
  restore(from.pop());
  toast(forward ? '已重做' : '已撤销');
}
function belongs(i, k) {
  for (let j = 0; j < 5 && i >= 0; j++) {
    if (i === k) return true;
    i = layout[i]?.parent ?? -1;
  }
  return false;
}
