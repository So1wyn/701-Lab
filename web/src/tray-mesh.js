// Build a new indexed mesh only when the edited geometry changes. Local units here are cm.
let lastShape = '',
  trayMaterials;
function trayMaterial(tint, field, rough, metal, rep, bump, variation, sand = false) {
  const textures = materialTextures;
  const params = {
    who: TRAY,
    env: envCube,
    eye0: point(spots[0].p),
    tint: point(tint),
    surface: new T.Vector4(rough, metal, 0.1, 0),
    profile: new T.Vector4(rep, bump, variation, sand ? -1 : 0),
    alpha: 1,
    microMap: textures[field],
    photoMap: textures.Powder,
    lightMapLab: textures.light,
    shade: mask.texture,
    feet: footprint.texture,
  };
  const uniforms = Object.fromEntries(Object.entries(params).map(([k, value]) => [k, { value }]));
  return new T.ShaderMaterial({
    uniforms: { ...uniforms, ...GL },
    vertexShader: vertex,
    fragmentShader: fragment,
    side: T.DoubleSide,
  });
}
function generateTray(t) {
  const q = t.ring,
    bottom = t.height - t.depth,
    H = t.height,
    inner = inset(q, 2.35),
    lip = inset(q, 0.3),
    rim = inset(q, 2.05),
    feet = inset(q, 4.75);
  const p = [],
    n = [],
    uv = [],
    irr = [],
    faces = Array.from({ length: 6 }, () => []);
  const P = ([x, z], y) => new V(x, y, z),
    up = new V(0, 1, 0),
    down = new V(0, -1, 0);
  function vertex(v, d, u, w, attenuation = 1) {
    p.push(v.x * 0.01, v.y * 0.01, v.z * 0.01);
    n.push(...d.toArray());
    uv.push(0.01 * u, 0.01 * w);
    const l = (56 + Math.max(0, d.y) * 74 + Math.min(0, d.y) * 30 + 8 * d.x - 9 * d.z) * attenuation;
    for (let c of [l, l * 0.962, l * 0.944]) irr.push(Math.log1p(c * 0.1) / 5.872118);
    return p.length / 3 - 1;
  }
  function tri(m, a, b, c, normal) {
    const A = new V().fromArray(p, 3 * a),
      B = new V().fromArray(p, 3 * b),
      C = new V().fromArray(p, 3 * c);
    if (B.sub(A).cross(C.sub(A)).dot(normal) < 0) faces[m].push(a, c, b);
    else faces[m].push(a, b, c);
  }
  function quad(m, a, b, c, d, dir) {
    const N = dir.clone().normalize(),
      U = b.clone().sub(a).normalize(),
      W = N.clone().cross(U);
    const j = p.length / 3;
    for (const pt of [a, b, c, d]) {
      const delta = pt.clone().sub(a);
      vertex(pt, N, delta.dot(U), delta.dot(W));
    }
    tri(m, j, j + 1, j + 2, N);
    tri(m, j, j + 2, j + 3, N);
  }
  const wood = t.finish ? 2 : 1;
  function fill(loop, z, sand) {
    const triangles = T.ShapeUtils.triangulateShape(
      loop.map((v) => new V2(...v)),
      []
    );
    const steps = !sand ? 1 : loop.length <= 8 ? 24 : 9;
    for (const [a, b, c] of triangles) {
      const A = loop[a],
        B = sub2(loop[b], A),
        C = sub2(loop[c], A);
      let prev = [];
      for (let i = 0; i <= steps; i++) {
        const row = [];
        for (let j = 0; j <= steps - i; j++) {
          const [x, y] = add2(add2(A, B, i / steps), C, j / steps);
          const d = sand
            ? new V(-0.016 * Math.cos(x * 0.17 + y * 0.06), 1, 0.013 * Math.sin(y * 0.24)).normalize()
            : down;
          const v = vertex(
            P(
              [x, y],
              z + (sand ? 0.094 * Math.sin(x * 0.17 + y * 0.06) + 0.054 * Math.cos(y * 0.24) : 0)
            ),
            d,
            x,
            y,
            sand &&
              (j === 0 || i === 0 || i + j === steps) &&
              loop.some((pt, k) => {
                const E = edge(loop, k),
                  D = sub2([x, y], pt);
                return (
                  Math.abs(cross2(E, D)) / len2(E) < 0.06 &&
                  dot2(E, D) >= -0.1 &&
                  dot2(E, D) <= dot2(E, E) + 0.1
                );
              })
              ? 0.66
              : 1
          );
          row.push(v);
          if (i) tri(sand ? 0 : wood, prev[j], prev[j + 1], v, d);
          if (i && j) tri(sand ? 0 : wood, row[j - 1], prev[j], v, d);
        }
        prev = row;
      }
    }
  }
  fill(inner, H - 3.4, true);
  fill(q, bottom, false);
  let walk = 0;
  q.forEach((A, i) => {
    const j = (i + 1) % q.length,
      E = norm2(edge(q, i)),
      F = [-E[1], E[0]],
      out = P(F, 0).negate(),
      L = len2(edge(q, i));
    const strip = (m, a, y, b, w, d) => quad(m, P(a[i], y), P(a[j], y), P(b[j], w), P(b[i], w), d);
    strip(wood, q, bottom + 0.9, q, H - 0.3, out);
    strip(wood, q, H - 0.3, lip, H, out.clone().add(up));
    strip(wood, lip, H, rim, H, up);
    strip(wood, rim, H, inner, H - 0.3, up.clone().sub(out));
    strip(wood, inner, H - 0.3, inner, H - 4, out.clone().negate());
    strip(3, q, bottom, q, bottom + 0.9, out);
    strip(3, lip, bottom - 2.2, lip, bottom, out);
    strip(3, lip, bottom - 2.2, inner, bottom - 2.2, down);
    for (let d = Math.ceil(walk + 0.0001) - walk; d < L; d++) {
      const tick = Math.round(walk + d),
        l = tick % 10 === 0 ? 1.24 : tick % 5 === 0 ? 0.93 : 0.49,
        w = tick % 5 === 0 ? 0.075 : 0.041;
      const M = add2(add2(A, E, d), F, 1.82),
        R = add2(M, F, -l);
      if (!inside(q, R) || inside(inner, M) || !inside(q, M)) continue;
      quad(
        t.finish ? 4 : 5,
        P(add2(M, E, -w), H + 0.022),
        P(add2(M, E, w), H + 0.022),
        P(add2(R, E, w), H + 0.022),
        P(add2(R, E, -w), H + 0.022),
        up
      );
    }
    walk += L;
    if (L > 13)
      for (const s of [3, L - 3])
        for (const y of [H - 3, bottom + 2.8]) {
          const mid = P(add2(add2(A, E, s), F, -0.044), y),
            v = vertex(mid.clone().addScaledVector(out, 0.08), out, 0, 0);
          for (let k = 0; k <= 12; k++) {
            const a = (k * Math.PI) / 6,
              j = vertex(
                mid
                  .clone()
                  .addScaledVector(P(E, 0), 0.38 * Math.cos(a))
                  .addScaledVector(up, 0.38 * Math.sin(a)),
                out,
                0,
                0
              );
            if (k) tri(4, v, j - 1, j, out);
          }
        }
  });
  const legs = [];
  function leg(pt) {
    if (!inside(q, pt) || legs.some((v) => len2(sub2(pt, v)) < 13)) return;
    const corners = [
      [-1, -1],
      [1, -1],
      [1, 1],
      [-1, 1],
    ];
    let size = 3.8;
    while (size > 1.5 && !corners.every((c) => inside(q, add2(pt, c, 0.62 * size)))) size -= 0.45;
    if (size <= 1.5) return;
    legs.push(pt);
    function box(m, y, z, r) {
      const line = corners.map((c) => add2(pt, c, r * 0.5));
      line.forEach((a, k) => {
        const b = line[(k + 1) % 4],
          e = edge(line, k);
        quad(m, P(a, y), P(b, y), P(b, z), P(a, z), new V(e[1], 0, -e[0]));
      });
      quad(m, ...line.map((pt) => P(pt, y)), down);
      quad(m, ...line.map((pt) => P(pt, z)), up);
    }
    box(5, 0, 1.15, size * 1.18);
    box(4, 1.15, 2.26, size * 0.68);
    box(3, 2.26, bottom, size);
    box(4, bottom - 3.5, bottom - 2.9, size * 1.13);
    box(3, bottom - 2.9, bottom, size * 1.24);
  }
  if (q.length <= 10)
    feet.forEach((v, i) => {
      leg(v);
      const e = edge(feet, i),
        count = Math.ceil(len2(e) / 168);
      for (let j = 1; j < count; j++) leg(add2(v, e, j / count));
    });
  else {
    const count = clamp(Math.ceil(walk / 96), 5, 14);
    for (let i = 0; i < count; i++) leg(feet[Math.floor((i * q.length) / count)]);
  }
  if (legs.length < 3) inner.forEach(leg);
  const geom = new T.BufferGeometry(),
    indices = [];
  for (const [name, values, count] of [
    ['position', p, 3],
    ['normal', n, 3],
    ['uv', uv, 2],
    ['irr', irr, 3],
    ['atlas', new Float32Array(uv.length), 2],
    ['photo', new Float32Array(uv.length), 2],
  ])
    geom.setAttribute(name, new T.Float32BufferAttribute(values, count));
  faces.forEach((a, i) => {
    if (a.length) {
      geom.addGroup(indices.length, a.length, i);
      for (const k of a) indices.push(k);
    }
  });
  geom.setIndex(indices);
  geom.computeBoundingBox();
  geom.computeBoundingSphere();
  return geom;
}
function syncTray() {
  if (!tray) {
    vertexIndex = -1;
    largePlan = false;
    return;
  }
  const signature = JSON.stringify(tray);
  if (signature === lastShape) return;
  if (!trayMaterials)
    trayMaterials = [
      trayMaterial([0.62, 0.441, 0.256], 'SandField', 0.89, 0, 2.15, 0.47, 0.39, true),
      trayMaterial([0.43, 0.244, 0.123], 'Ash', 1.45, 0.035, 1.42, 0.11, 0.24),
      trayMaterial([0.039, 0.046, 0.062], 'Brushed', 0.34, 0.69, 2, 0.09, 0.18),
      trayMaterial([0.061, 0.071, 0.082], 'Powder', 0.39, 0.44, 1, 0.075, 0.11),
      trayMaterial([0.58, 0.62, 0.67], 'Brushed', 0.24, 0.86, 3, 0.05, 0.09),
      trayMaterial([0.014, 0.016, 0.018], 'Powder', 0.71, 0, 2, 0.14, 0.1),
    ];
  lastShape = signature;
  const g = generateTray(tray),
    box = g.boundingBox;
  const shadow = new T.BufferGeometry();
  shadow.setAttribute('position', g.attributes.position);
  shadow.setIndex(g.index);
  if (!parts[TRAY]) {
    const mat = new T.ShaderMaterial({
      vertexShader: castVS,
      fragmentShader: castFS,
      side: T.DoubleSide,
      uniforms: { direction: GL.direction, who: { value: TRAY }, supportHeight: { value: 0.0217 } },
    });
    parts[TRAY] = new T.Mesh(g, trayMaterials);
    casts[TRAY] = new T.Mesh(shadow, mat);
    casts[TRAY].frustumCulled = false;
    casts[TRAY].matrixAutoUpdate = parts[TRAY].matrixAutoUpdate = false;
    world.add(parts[TRAY]);
    castWorld.add(casts[TRAY]);
  } else {
    parts[TRAY].geometry.dispose();
    casts[TRAY].geometry.dispose();
    parts[TRAY].geometry = g;
    casts[TRAY].geometry = shadow;
  }
  pickers[TRAY] = {
    k: TRAY,
    mesh: parts[TRAY],
    box,
    inverse: new M4(),
    rows: [{ box, start: 0, end: g.index.count }],
  };
  pivots[TRAY] = [box.getCenter(new V()).toArray(), box.getSize(new V()).multiplyScalar(0.5).toArray()];
  byId[TRAY].h.fromArray(pivots[TRAY][1]);
}
