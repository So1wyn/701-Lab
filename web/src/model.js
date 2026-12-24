function transform(k, origin, p, a = 0, sy = 1) {
  const m = parts[k];
  if (!m) return;
  const t = turn(origin, a);
  t.y *= sy;
  m.matrix
    .makeRotationY(-a)
    .scale(new V(1, sy, 1))
    .setPosition(p.x - t.x, p.y - t.y, p.z - t.z);
  m.matrixWorldNeedsUpdate = true;
  casts[k].matrix.copy(m.matrix);
  casts[k].matrixWorldNeedsUpdate = true;
  if (pickers[k]) pickers[k].inverse.copy(m.matrix).invert();
}
function rigAt(r) {
  const t = tracks[r],
    h = poses[r],
    point = t.at(h.d),
    a = angles(t.heading(h.d) - t.angle);
  return { p: point.sub(t.origin).add(base[55 + r].p), a };
}
function applyRig(r) {
  const k = 55 + r,
    b = 120 + 10 * r,
    origin = base[k].p,
    { p, a } = rigAt(r),
    h = poses[r].h,
    f = (r ? 0.72 : 0.5) * h;
  layout[k].p = p.clone();
  layout[k].a = a;
  function section(id, offset, scale = 1) {
    let center = point(pivots[id][0]),
      dest = p.clone().add(turn(center.clone().sub(origin), a));
    dest.y += offset;
    transform(id, center, dest, a, scale);
  }
  section(k, 0);
  section(b + 1, f / 2, 1 - f / 0.236);
  section(b + 2, f);
  section(b + 3, (f + h) / 2, 1 - (h - f) / (r ? 0.089 : 0.224));
  section(b + 4, h);
  if (!r) section(125, h / 2, 1 - h / 0.62708);
  if (autoFollow && selected === k) followArm();
}
function apply(k = null) {
  if (k === null || k === TRAY) syncTray();
  for (const [id, m] of Object.entries(parts)) {
    const enabled = +id === 0 || visible(+id);
    m.visible = enabled;
    casts[id].visible = enabled;
  }
  if (!visible(selected)) {
    selected = 0;
    autoFollow = false;
  }
  if (hover && !visible(hover)) unhover();
  for (let id of unitList)
    if (k == null || belongs(id, k)) {
      let u = layout[id];
      transform(id, id === TRAY ? new V() : base[id].p, u.p, u.a);
    }
  if (k == null) {
    applyRig(0);
    applyRig(1);
  }
  touchChange();
}
function drive(r, d, h, fromSlider = false) {
  if (!visible(55 + r)) return;
  const [lo, hi] = bounds[r],
    p = poses[r],
    length = tracks[r].length;
  p.d = fromSlider ? clamp(d, 0, length - 0.0000001) : wrap(d, length);
  p.h = clamp(h, lo, hi);
  applyRig(r);
  touchChange();
  readouts();
}
const volumes = boxes.map(([id, c, h]) => ({ id, offset: point(c).sub(base[id].p), h: point(h) }));
function worldBox(b, node) {
  const c = turn(b.offset, node.a).add(node.p);
  let co = Math.cos(node.a),
    si = Math.sin(node.a),
    { x, y, z } = b.h;
  return {
    id: b.id,
    c,
    h: b.h,
    a: node.a,
    co,
    si,
    wx: Math.abs(co * x) + Math.abs(si * z),
    wz: Math.abs(si * x) + Math.abs(co * z),
  };
}
function overlap(u, v) {
  let d = Math.min(
    u.h.y + v.h.y - Math.abs(u.c.y - v.c.y),
    u.wx + v.wx - Math.abs(u.c.x - v.c.x),
    u.wz + v.wz - Math.abs(u.c.z - v.c.z)
  );
  if (d <= 0) return 0;
  const x = u.c.x - v.c.x,
    z = u.c.z - v.c.z,
    a = Math.abs(u.co * v.co + u.si * v.si),
    b = Math.abs(u.si * v.co - u.co * v.si);
  return Math.max(
    0,
    Math.min(
      d,
      u.h.x + v.h.x * a + v.h.z * b - Math.abs(x * u.co + z * u.si),
      u.h.z + v.h.x * b + v.h.z * a - Math.abs(-x * u.si + z * u.co),
      v.h.x + u.h.x * a + u.h.z * b - Math.abs(x * v.co + z * v.si),
      v.h.z + u.h.x * b + u.h.z * a - Math.abs(-x * v.si + z * v.co)
    )
  );
}
function allowed(tree, k, returning = false) {
  const moved = [],
    fixed = [];
  if (!fitTray(tree, k)) return false;
  for (const b of volumes) {
    if (stored.includes(b.id)) continue;
    if (b.id in tree)
      moved.push([worldBox(b, tree[b.id]), worldBox(b, layout[b.id]), worldBox(b, base[b.id])]);
    else if (collision) fixed.push(worldBox(b, layout[b.id]));
  }
  for (const [p, old, home] of moved) {
    const t = byId[p.id].type;
    if (
      t !== 'Surface' &&
      !(t === 'Shelf' && tree[p.id].parent >= 0) &&
      (p.c.x - p.wx < Math.min(-3.64, home.c.x - home.wx) - 0.00001 ||
        p.c.x + p.wx > Math.max(4.24, home.c.x + home.wx) + 0.00001 ||
        p.c.z - p.wz < Math.min(2.36, home.c.z - home.wz) - 0.00001 ||
        p.c.z + p.wz > Math.max(7.39, home.c.z + home.wz) + 0.00001)
    )
      return false;
    for (let q of fixed) {
      if (q.id === tree[p.id].parent) continue;
      const pen = overlap(p, q);
      if (pen < 0.0005 || (!returning && pen <= overlap(old, q) + 0.000001)) continue;
      if (
        p.c.distanceTo(home.c) < 0.00002 &&
        layout[q.id].p.distanceTo(base[q.id].p) < 0.00002 &&
        Math.abs(p.a) + Math.abs(q.a) < 0.00002
      )
        continue;
      return false;
    }
  }
  return true;
}
const cabinets = [47, 48, 49, 50, 51, 52, 53, 54];
function marginFor(k) {
  const o = byId[k];
  return o.type === 'Shelf'
    ? Math.min(o.h.x, o.h.z) * 0.76
    : ({ 28: 0.07, 101: 0.14, 105: 0.12, 109: 0.04, 107: 0.08, 108: 0.08 }[k] ?? 0.089);
}
function place(k, dest, angle, forceParent = null) {
  const item = byId[k],
    now = layout[k];
  let parent = now.parent;
  if (!visible(k) || (forceParent > 0 && !visible(forceParent))) return false;
  const shelf = item.type === 'Shelf';
  if (shelf && (forceParent === -1 || (parent < 0 && forceParent == null))) {
    dest.y = 0.0218 + item.h.y;
    parent = -1;
  } else if (item.type === 'Surface' || shelf) {
    let best = Infinity,
      newP = now.p;
    for (const j of shelf ? cabinets : desks) {
      if (!visible(j)) continue;
      if ((k === 28 && j !== 27) || (forceParent !== null && j !== forceParent)) continue;
      let table = layout[j],
        h = byId[j].h,
        v = turn(dest.clone().sub(table.p), -table.a);
      let margin = marginFor(k);
      const snap = now.parent === j ? turn(now.p.clone().sub(table.p), -table.a) : new V();
      let dx = Math.max(h.x - margin, Math.abs(snap.x)),
        dz = Math.max(h.z - margin, Math.abs(snap.z));
      v.x = clamp(v.x, -dx, dx);
      v.z = clamp(v.z, -dz, dz);
      v.y = h.y + base[k].p.y - base[item.parent].p.y - byId[item.parent].h.y;
      const next = turn(v, table.a).add(table.p);
      let cost = Math.hypot(dest.x - next.x, dest.z - next.z) + (j === now.parent ? 0 : 0.014);
      if (cost < best) {
        best = cost;
        parent = j;
        newP = next;
      }
    }
    dest = newP;
  } else if (item.type === 'Panel') {
    const pole = layout[28],
      home = base[k].p.clone().sub(base[28].p),
      v = turn(dest.clone().sub(pole.p), -pole.a);
    v.x = clamp(v.x, home.x - 0.03, home.x + 0.03);
    v.z = clamp(v.z, home.z - 0.06, home.z + 0.06);
    v.y = home.y;
    dest = turn(v, pole.a).add(pole.p);
    angle = pole.a + clamp(angles(angle - pole.a), -15 * rad, 15 * rad);
  } else dest.y = now.p.y;
  const yaw = angles(angle - now.a);
  if (dest.distanceToSquared(now.p) < 1e-11 && Math.abs(yaw) < 0.000001) return false;
  const trial = {};
  for (let id of unitList)
    if (belongs(id, k)) {
      let n = layout[id];
      trial[id] = {
        p: turn(n.p.clone().sub(now.p), yaw).add(dest),
        a: angles(n.a + yaw),
        parent: id === k ? parent : n.parent,
      };
    }
  if (!allowed(trial, k)) return false;
  Object.assign(layout, trial);
  return true;
}
function translateObject(k, delta, turnBy = 0) {
  if (!visible(k) || isRig(k)) return false;
  delta.y = 0;
  let moved = false;
  if (turnBy) moved = place(k, layout[k].p.clone(), layout[k].a + turnBy);
  if (delta.lengthSq() > 1e-10) {
    if (
      byId[k].type === 'Surface' ||
      byId[k].type === 'Shelf' ||
      (storageCategory(k) >= 0 && delta.length() > 0.05)
    )
      moved = place(k, layout[k].p.clone().add(delta), layout[k].a) || moved;
    else {
      delta.clampLength(0, 1.5);
      let steps = Math.max(1, Math.ceil(delta.length() / 0.019));
      delta.multiplyScalar(1 / steps);
      for (let i = 0; i < steps; i++) {
        let pass = place(k, layout[k].p.clone().add(delta), layout[k].a);
        if (!pass && delta.x && delta.z)
          for (let d of [new V(delta.x, 0, 0), new V(0, 0, delta.z)])
            pass = place(k, layout[k].p.clone().add(d), layout[k].a) || pass;
        if (!pass) break;
        moved = true;
      }
    }
  }
  if (moved) apply(k);
  return moved;
}
function resetSingle() {
  let k = selected;
  if (!k) return;
  transactionFor(() => {
    if (isRig(k)) drive(k - 55, 0, 0);
    else {
      let n = base[k],
        p = n.p.clone(),
        a = n.a;
      if (n.parent > 0) {
        let t = layout[n.parent];
        p = turn(p.sub(base[n.parent].p), t.a).add(t.p);
        a = t.a;
      }
      if (place(k, p, a, n.parent)) apply(k);
      else if (layout[k].p.distanceTo(p) > 0.01) toast('原位受阻，请先移开旁边的物件');
    }
  });
}

// Accelerate exact hit tests with the per-object spatial bounds exported from the scene.
function preparePick(raw) {
  const a = new Int32Array(raw);
  for (let i = 0; i < a.length; i += 8) {
    const k = a[i],
      mesh = parts[k];
    let item = (pickers[k] ??= {
      k,
      mesh,
      inverse: new M4(),
      box: mesh.geometry.boundingBox,
      rows: [],
      offset: 0,
    });
    const v = (j) => new V(a[j] * 0.001, a[j + 1] * 0.001, a[j + 2] * 0.001);
    item.rows.push({
      box: new T.Box3(v(i + 2), v(i + 5)),
      start: item.offset,
      end: (item.offset += a[i + 1]),
    });
  }
  for (let p of pickers)
    if (p && p.offset !== p.mesh.geometry.index.count) throw Error('拾取网格不完整');
}
function setRay(x, y) {
  syncCamera();
  pointer.set((2 * x) / innerWidth - 1, 1 - (2 * y) / innerHeight);
  ray.setFromCamera(pointer, cam);
  return ray.ray;
}
function pick(x, y, wantStatic = false) {
  const r = setRay(x, y),
    local = new T.Ray(),
    a = new V(),
    b = new V(),
    c = new V(),
    h = new V();
  let closest = Infinity,
    hit = null;
  function test(obj) {
    if (!obj || !obj.mesh.visible) return;
    const { k, mesh, box, rows, inverse } = obj;
    local.copy(r).applyMatrix4(inverse);
    if (!local.intersectsBox(box)) return;
    const idx = mesh.geometry.index.array,
      verts = mesh.geometry.attributes.position.array;
    for (const row of rows) {
      if (!local.intersectBox(row.box, h)) continue;
      if (
        !row.box.containsPoint(local.origin) &&
        h.applyMatrix4(mesh.matrix).distanceToSquared(eye) > closest
      )
        continue;
      for (let i = row.start; i < row.end; i += 3) {
        a.fromArray(verts, idx[i] * 3);
        b.fromArray(verts, idx[i + 1] * 3);
        c.fromArray(verts, idx[i + 2] * 3);
        if (!local.intersectTriangle(a, b, c, false, h)) continue;
        const ds = h.applyMatrix4(mesh.matrix).distanceToSquared(eye);
        if (ds >= closest || ds < 0.000225) continue;
        closest = ds;
        hit = { id: idOf(k), part: k, distance: Math.sqrt(ds), point: h.clone() };
        if (k === 0 && !wantStatic) return;
      }
    }
  }
  for (let i = 1; i < pickers.length; i++) test(pickers[i]);
  if (hit || wantStatic) test(pickers[0]);
  return hit?.id || wantStatic ? hit : null;
}
function onPlane(x, y, height) {
  const r = setRay(x, y),
    d = (height - eye.y) / r.direction.y;
  return d > 0.015 && d < 14 ? r.at(d, new V()) : null;
}
function floorMotion(dx, dy) {
  return new V(Math.cos(yaw) * dx + Math.sin(yaw) * dy, 0, -Math.sin(yaw) * dx + Math.cos(yaw) * dy);
}
function vacant(x, y, z, dynamic = true) {
  if (x < -3.64 || x > 4.12 || y < 0.165 || y > 2.515 || z < 2.42 || z > 7.29) return false;
  if ((x < -3.15 && z < 2.95) || (x > 3.55 && z < 3.11)) return false;
  const a = Math.floor((x + 4.2) * 25),
    h = Math.floor(y / 0.09),
    b = Math.floor((z - 1.92) * 25),
    bits = 7 << (h - 1);
  for (let j = -2; j <= 2; j++)
    for (let i = -2; i <= 2; i++)
      if (i * i + j * j <= 5 && room[(j + b) * 220 + i + a] & bits) return false;
  if (
    dynamic &&
    visible(TRAY) &&
    y < 0.1 + tray.height * 0.01 &&
    inside(worldRing(), [100 * x, 100 * z])
  )
    return false;
  if (dynamic)
    for (const box of volumes) {
      if (stored.includes(box.id)) continue;
      let { c, h, co, si } = worldBox(box, layout[box.id]);
      if (Math.abs(c.y - y) > h.y + 0.054) continue;
      if (
        Math.abs((x - c.x) * co + (z - c.z) * si) < h.x + 0.07 &&
        Math.abs(-(x - c.x) * si + (z - c.z) * co) < h.z + 0.07
      )
        return false;
    }
  return true;
}
function walk(v) {
  const n = Math.max(1, Math.ceil(v.length() / 0.026));
  v.divideScalar(n);
  let dynamic = vacant(eye.x, eye.y, eye.z);
  for (let i = 0; i < n; i++) {
    if (v.x && vacant(eye.x + v.x, eye.y, eye.z, dynamic)) eye.x += v.x;
    if (v.z && vacant(eye.x, eye.y, eye.z + v.z, dynamic)) eye.z += v.z;
    if (v.y && vacant(eye.x, eye.y + v.y, eye.z, dynamic)) eye.y += v.y;
  }
  dirty = true;
}
