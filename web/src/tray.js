// Tray plan coordinates are local centimetres, CCW, with an inset for a 23.5 mm rim.
const add2 = (a, b, t = 1) => [a[0] + b[0] * t, a[1] + b[1] * t],
  sub2 = (a, b) => add2(a, b, -1);
const dot2 = (a, b) => a[0] * b[0] + a[1] * b[1],
  cross2 = (a, b) => a[0] * b[1] - a[1] * b[0],
  len2 = (v) => Math.hypot(...v);
const norm2 = (v) => v.map((x) => x / (len2(v) || 1)),
  edge = (q, i) => sub2(q[(i + 1) % q.length], q[i]);
const areaCM = (q) => q.reduce((s, p, i) => s + cross2(p, q[(i + 1) % q.length]), 0) / 2;
function dimensions(q) {
  const low = [0, 1].map((i) => Math.min(...q.map((v) => v[i]))),
    high = [0, 1].map((i) => Math.max(...q.map((v) => v[i])));
  return { size: sub2(high, low), center: add2(low, high).map((v) => v / 2) };
}
function worldPoint([x, z], u, v, a) {
  return [u + x * Math.cos(a) - z * Math.sin(a), v + x * Math.sin(a) + z * Math.cos(a)];
}
function worldRing(t = tray, n = layout[TRAY]) {
  return t.ring.map((v) => worldPoint(v, n.p.x * 100, n.p.z * 100, n.a));
}
function inRoom(q) {
  return q.every(([x, z]) => x >= -360.001 && x <= 422.001 && z >= 238.999 && z <= 738.001);
}
function inside(q, p) {
  let yes = false;
  for (let i = 0; i < q.length; i++) {
    const a = q[i],
      b = q[(i + 1) % q.length];
    if (a[1] > p[1] !== b[1] > p[1] && p[0] < ((b[0] - a[0]) * (p[1] - a[1])) / (b[1] - a[1]) + a[0])
      yes = !yes;
  }
  return yes;
}
function intersects(a, b, c, d) {
  const side = (a, b, p) => cross2(sub2(b, a), sub2(p, a)),
    on = (a, b, p, s) => Math.abs(s) < 1e-6 && dot2(sub2(p, a), sub2(p, b)) <= 1e-6;
  const s = side(a, b, c),
    t = side(a, b, d),
    u = side(c, d, a),
    v = side(c, d, b);
  return (
    (s * t < 0 && u * v < 0) || on(a, b, c, s) || on(a, b, d, t) || on(c, d, a, u) || on(c, d, b, v)
  );
}
function inset(q, d) {
  return q.map((p, i) => {
    const a = norm2(edge(q, (i + q.length - 1) % q.length)),
      b = norm2(edge(q, i));
    return add2(p, [-a[1] - b[1], a[0] + b[0]], d / Math.max(0.001, 1 + dot2(a, b)));
  });
}
function simple(q, min) {
  if (areaCM(q) < 0.01) return false;
  for (let i = 0; i < q.length; i++) {
    if (len2(edge(q, i)) < min || dot2(norm2(edge(q, i)), norm2(edge(q, (i + 1) % q.length))) < -0.972)
      return false;
    for (let j = i + 2; j < q.length; j++)
      if ((i || j !== q.length - 1) && intersects(q[i], q[i + 1], q[j], q[(j + 1) % q.length]))
        return false;
  }
  return true;
}
function usable({ ring: q, height, depth, finish }) {
  if (
    q.length < 3 ||
    q.length > 48 ||
    height < 30 ||
    height > 125 ||
    depth < 8 ||
    depth > 24 ||
    ![0, 1].includes(finish) ||
    !simple(q, 2.5)
  )
    return false;
  const [x, z] = dimensions(q).size;
  if (x < 34.999 || x > 600.001 || z < 34.999 || z > 440.001 || areaCM(q) < 450) return false;
  const inner = inset(q, 2.35);
  return (
    simple(inner, 0.3) && inner.every((p, i) => inside(q, p) && dot2(edge(q, i), edge(inner, i)) > 0)
  );
}
function fitTray(tree, k, t = tray) {
  if (!t || stored.includes(TRAY)) return true;
  const n = tree[TRAY] || layout[TRAY],
    q = worldRing(t, n);
  if (!inRoom(q)) return false;
  if (!collision) return true;
  const { size, center } = dimensions(q);
  for (const b of volumes) {
    if ((k !== TRAY && !(b.id in tree)) || stored.includes(b.id)) continue;
    const { c, h, a, wx, wz } = worldBox(b, tree[b.id] || layout[b.id]);
    if (
      c.y - h.y > n.p.y + t.height / 100 ||
      Math.abs(c.x * 100 - center[0]) > wx * 100 + size[0] / 2 ||
      Math.abs(c.z * 100 - center[1]) > wz * 100 + size[1] / 2
    )
      continue;
    const r = [
      [-1, -1],
      [1, -1],
      [1, 1],
      [-1, 1],
    ].map(([x, z]) => worldPoint([x * h.x * 100, z * h.z * 100], c.x * 100, c.z * 100, a));
    if (
      inside(q, r[0]) ||
      inside(r, q[0]) ||
      q.some((p, i) => r.some((v, j) => intersects(p, q[(i + 1) % q.length], v, r[(j + 1) % 4])))
    )
      return false;
  }
  return true;
}
function preset(type, x, z) {
  let q = [
    [-1, -1],
    [1, -1],
    [1, 1],
    [-1, 1],
  ];
  if (type === 2)
    q = [
      [-1, -1],
      [1, -1],
      [1, -0.09],
      [-0.02, -0.09],
      [-0.02, 1],
      [-1, 1],
    ];
  if (type === 1 || type === 3) {
    const n = type === 1 ? 28 : 6;
    q = Array.from({ length: n }, (_, i) => [
      Math.cos((i * 2 * Math.PI) / n),
      Math.sin((i * 2 * Math.PI) / n) / (n === 6 ? Math.sqrt(0.75) : 1),
    ]);
  }
  return q.map((p) => [(p[0] * x) / 2, (p[1] * z) / 2]);
}
let vertexIndex = -1,
  snapGrid = false,
  largePlan = false;
function addTray() {
  if (stored.includes(TRAY)) {
    inventoryAction([TRAY], true);
    if (visible(TRAY)) focusTray();
    return;
  }
  if (tray) {
    focusTray();
    return;
  }
  for (const length of [150, 125, 105, 80, 60]) {
    const t = { ring: preset(0, length, 0.62 * length), height: 76, depth: 15, finish: 0 };
    for (const [dx, dz] of rings(14, 0.16)) {
      const n = { p: new V(0.28 + dx, 0.0217, 4.77 + dz), a: 0, parent: -1 };
      if (!fitTray({ [TRAY]: n }, TRAY, t)) continue;
      transactionFor(() => {
        tray = t;
        layout[TRAY] = n;
        selected = TRAY;
        apply(TRAY);
      });
      focusTray();
      return;
    }
  }
  toast('空地不足，请先移开物件');
}
function setTray(t, recenter = true) {
  const n = layout[TRAY];
  if (!usable(t) || !fitTray({}, TRAY, t)) return false;
  if (recenter) {
    const c = dimensions(t.ring).center;
    t.ring = t.ring.map((p) => sub2(p, c));
    n.p.add(turn(new V(c[0] / 100, 0, c[1] / 100), n.a));
  }
  selected = TRAY;
  tray = t;
  apply(TRAY);
  return true;
}
function focusTray() {
  selected = TRAY;
  manual();
  const center = layout[TRAY].p.clone();
  center.y = tray.height * 0.0071 + 0.0217;
  const dir = new V(0.28 - center.x, 0, 4.8 - center.z);
  if (dir.length() < 0.7) dir.set(0.91, 0, 0.44);
  const l = clamp(len2(dimensions(tray.ring).size) * 0.01, 1.32, 2.89);
  eye.copy(center).addScaledVector(dir.normalize(), l);
  eye.y = clamp(tray.height * 0.01 + l * 0.56, 1.37, 2.21);
  eye.x = clamp(eye.x, -2.65, 3.4);
  eye.z = clamp(eye.z, 3.21, 6.47);
  look(center.sub(eye));
  fov = portrait(clamp(50 + (l - 1.56) * 10, 49, 69));
  if (panel === 'decor' && innerWidth > 850) yaw -= 0.2;
  updateUI();
}
