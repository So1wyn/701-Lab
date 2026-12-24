// The copy kept in a layout retains transforms, even for items stored separately.
const areas = [
  [46, 47, 48, 49, 50, 51, 52, 53, 54],
  [57, 58, 59, 60, 61],
  [37, 63, 64, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 90],
  [25, 36, 62, 66, 78, 86, 87, 91, 92, 93],
];
const storageCategory = (k) => areas.findIndex((a) => a.includes(k));
const category = (k) => {
  const t = byId[k].type;
  return ['Desk', 'Chair'].includes(t)
    ? 1
    : ['Tower', 'Surface', 'Panel'].includes(t) || k === 87
      ? 2
      : t === 'Cabinet' || storageCategory(k) === 2 || k === 86
        ? 3
        : isRig(k) || k === TRAY
          ? 5
          : 4;
};
function pack(k) {
  if (!visible(k)) return 0;
  let count = 1;
  for (const child of available())
    if (child !== k && visible(child) && belongs(child, k)) {
      linked.add(child);
      stored.unshift(child);
      count++;
    }
  stored.unshift(k);
  return count;
}
function packedWith(k, parent) {
  while (k > 0 && k !== parent && linked.has(k)) k = layout[k].parent;
  return k === parent;
}
function tryReturn(k) {
  if (!stored.includes(k)) return 0;
  const prev = stored.slice(),
    group = stored.filter((id) => packedWith(id, k));
  let root = k;
  while (stored.includes(layout[root].parent)) {
    root = layout[root].parent;
    group.push(root);
  }
  stored = stored.filter((i) => !group.includes(i));
  let relocated = false;
  if (!isRig(root)) {
    const origin = layout[root],
      kind = byId[root].type;
    const family = unitList.filter((i) => belongs(i, root)),
      tree = {};
    function attempt(dest, parent) {
      const delta = dest.clone().sub(origin.p);
      for (const id of family) tree[id] = { ...layout[id], p: layout[id].p.clone().add(delta) };
      tree[root].parent = parent;
      if (!allowed(tree, root, true)) return false;
      Object.assign(layout, tree);
      return true;
    }
    function freeSpot() {
      if (kind === 'Panel') return false;
      if (origin.parent >= 0 && ['Shelf', 'Surface'].includes(kind)) {
        const choices = kind === 'Shelf' ? cabinets : root === 28 ? [27] : desks;
        for (const j of [origin.parent, ...choices.filter((v) => v !== origin.parent)]) {
          if (!visible(j)) continue;
          const support = layout[j],
            h = byId[j].h,
            m = marginFor(root),
            home = base[root].parent;
          const offset =
            j === origin.parent ? turn(origin.p.clone().sub(support.p), -support.a) : new V();
          for (const [x, z] of rings(24, 0.05)) {
            const point = new V(
              x + offset.x,
              h.y + base[root].p.y - base[home].p.y - byId[home].h.y,
              z + offset.z
            );
            if (Math.abs(point.x) > Math.max(0, h.x - m) || Math.abs(point.z) > Math.max(0, h.z - m))
              continue;
            if (attempt(turn(point, support.a).add(support.p), j)) return true;
          }
        }
        if (kind === 'Surface') return false;
      }
      const p = origin.p.clone();
      if (kind === 'Shelf') p.y = 0.0218 + byId[root].h.y;
      for (const [dx, dz] of rings(70, 0.12)) {
        const dest = p.clone().add(new V(dx, 0, dz));
        if (dest.x < -3.9 || dest.x > 4.38 || dest.z < 2.18 || dest.z > 7.53) continue;
        if (attempt(dest, -1)) return true;
      }
      return false;
    }
    if (!attempt(origin.p, origin.parent)) {
      if (!freeSpot()) {
        stored = prev;
        return 0;
      }
      relocated = true;
    }
  }
  linked = new Set([...linked].filter((i) => stored.includes(i) && stored.includes(layout[i].parent)));
  return relocated ? -group.length : group.length;
}
function* rings(radius, step) {
  yield [0, 0];
  for (let r = 1; r <= radius; r++)
    for (let i = -r; i <= r; i++)
      for (const side of [-1, 1]) {
        yield [i * step, r * step * side];
        if (Math.abs(i) < r) yield [r * step * side, i * step];
      }
}
let inventoryFolded = false,
  tabStored = true,
  filter = 0,
  page = 0,
  area = 0;
const inventoryRows = () =>
  (tabStored ? stored : available().filter(visible)).filter((k) => !filter || category(k) === filter);
function inventoryAction(ids, take, fromScene = false) {
  if (!ids.length || !ids[0]) {
    toast('先选中物件，或按 I 从列表选择');
    return;
  }
  let count = 0,
    moved = false;
  function depth(k) {
    let n = 0;
    while (layout[k].parent > 0) {
      n++;
      k = layout[k].parent;
    }
    return n;
  }
  transactionFor(() => {
    for (const k of ids.slice().sort((a, b) => depth(a) - depth(b))) {
      const n = take ? tryReturn(k) : pack(k);
      count += Math.abs(n);
      moved ||= n < 0;
    }
    if (take && ids.length === 1 && count) {
      selected = ids[0];
      autoFollow = false;
    }
    if (ids.length > 1) {
      tabStored = !take || ids.some((i) => stored.includes(i));
      page = filter = 0;
    }
    apply();
  });
  // Packing from the 3D view never opens a panel or resets the list the user hid.
  if (fromScene && panel === 'decor' && ids.includes(TRAY) && !visible(TRAY)) openPanel();
  const left = take ? ids.filter((k) => stored.includes(k)).length : 0;
  toast(
    !count
      ? '没有可用空位，物件仍在收纳中'
      : (take ? '已取回 ' : '已收起 ') +
          count +
          ' 件' +
          (left ? '，还有 ' + left + ' 件需要空位' : moved ? ' · 原位被占，已放到附近空位' : ' · 可撤销')
  );
}
function takeOut(k) {
  if (!visible(k) || storageCategory(k) < 0) return;
  const before = collision;
  collision = true;
  const n = layout[k];
  try {
    for (const [x, z] of rings(14, 0.15)) {
      const p = new V(-0.16 + x, n.p.y, 5.04 + z);
      if (p.distanceTo(n.p) < 0.28) continue;
      begin();
      if (place(k, p, n.a, byId[k].type === 'Shelf' ? -1 : null)) {
        apply(k);
        station(0);
        select(k);
        commit();
        toast('已搬到空地 · R 归位');
        return;
      }
    }
    commit();
    toast('请先腾出足够的空地');
  } finally {
    collision = before;
    updateUI();
  }
}
