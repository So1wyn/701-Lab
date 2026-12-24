const button = (caption, key, extra = '') =>
  '<button data-do="' + key + '" ' + extra + '>' + caption + '</button>';
function bind(root, fn) {
  root.onclick = (e) => {
    const op = e.target.closest('[data-do]')?.dataset.do;
    if (op !== undefined) fn(op);
  };
}
const elText = (s) => {
  const t = document.createElement('span');
  t.textContent = String(s);
  return t.innerHTML;
};
function renderStorage() {
  let html =
    '<div class="tabs">' +
    ['机柜', '脚架', '箱筐', '其他']
      .map((x, i) => button(x, 'area' + i, i === area ? 'class="active"' : ''))
      .join('') +
    '</div>';
  const ids = areas[area].filter(visible);
  for (const k of ids)
    html +=
      '<div class="entry ' +
      (selected === k ? 'chosen' : '') +
      '">' +
      button(byId[k].name, 'sel' + k) +
      button('移出', 'out' + k, 'class="secondary"') +
      '</div>';
  $('storageBody').innerHTML =
    html +
    '<p>' +
    (ids.length ? '点名称选中　·　移出到空地　·　R 归位' : '本类物件已收起，按 I 取回') +
    '</p>';
}
function showInventory(show) {
  tabStored = show;
  filter = page = 0;
  openPanel('inventory');
}
function renderInventory() {
  const count = stored.length,
    rows = inventoryRows(),
    pages = Math.max(1, Math.ceil(rows.length / 9));
  page = clamp(page, 0, pages - 1);
  const activeClass = (ok) => (ok ? 'class="active"' : '');
  let html =
    '<div class="tabs">' +
    button('已收纳　' + count, 'in', activeClass(tabStored)) +
    button('场景中　' + (available().length - count), 'scene', activeClass(!tabStored)) +
    '</div>';
  html +=
    '<div class="row filters">' +
    ['全部', '桌椅', '电脑', '柜箱', '器材', '实验']
      .map((v, i) => button(v, 'cat' + i, activeClass(filter === i)))
      .join('') +
    '</div>';
  for (const k of rows.slice(page * 9, page * 9 + 9)) {
    const n = (tabStored ? stored : available().filter(visible)).filter(
      (i) => i !== k && (tabStored ? packedWith(i, k) : belongs(i, k))
    ).length;
    const tip =
      tabStored && stored.includes(layout[k].parent)
        ? '带回支撑物'
        : n
          ? '另带 ' + n + ' 件'
          : k === 145
            ? '保留轮廓'
            : isRig(k)
              ? '原轨位'
              : '';
    const label = svg(iconFor(k)) + byId[k].name;
    html +=
      '<div class="entry ' +
      (selected === k ? 'chosen' : '') +
      '">' +
      button(label, 'sel' + k) +
      '<small>' +
      tip +
      '</small>' +
      button(tabStored ? '取回' : '收起', 'swap' + k, 'class="secondary"') +
      '</div>';
  }
  if (!rows.length)
    html +=
      '<div class="empty"><strong>' +
      (filter ? '本类暂无物件' : tabStored ? '收纳栏是空的' : '物件已经全部收起') +
      '</strong><p>' +
      (filter
        ? '选择全部查看其他物件'
        : tabStored
          ? '到“场景中”挑选，或选中物件按 T'
          : '切换到“已收纳”即可取回') +
      '</p></div>';
  html +=
    '<div class="row pager">' +
    button('上一页', 'prev', page ? '' : 'disabled') +
    (page + 1) +
    ' / ' +
    pages +
    button('下一页', 'next', page + 1 < pages ? '' : 'disabled') +
    (rows.length
      ? button(
          (filter ? '本类' : '全部') + (tabStored ? '取回' : '收起') + ' (' + rows.length + ')',
          'batch',
          'class="batch"'
        )
      : '') +
    '</div>';
  $('invBody').innerHTML =
    html +
    '<p>' +
    (tabStored ? '优先回原位，受阻时寻找空位　·　可撤销' : '收起桌柜会带上附属物品　·　Ctrl + Z 撤销') +
    '</p>';
}
function inventoryButtons() {
  const selectRow = (k) => {
    selected = k;
    autoFollow = false;
    updateUI();
  };
  bind($('storageBody'), (x) => {
    if (x.startsWith('area')) {
      area = +x.slice(4);
      renderStorage();
    }
    if (x.startsWith('sel')) selectRow(+x.slice(3));
    if (x.startsWith('out')) takeOut(+x.slice(3));
  });
  bind($('invBody'), (x) => {
    if (x === 'in' || x === 'scene') return showInventory(x === 'in');
    if (x.startsWith('sel')) {
      const k = +x.slice(3);
      if (!tabStored) selectRow(k);
      else inventoryAction([k], true);
      return;
    }
    if (x.startsWith('cat')) {
      filter = +x.slice(3);
      page = 0;
    }
    if (x === 'next') page++;
    if (x === 'prev') page--;
    if (x.startsWith('swap')) return inventoryAction([+x.slice(4)], tabStored);
    if (x === 'batch') return inventoryAction(inventoryRows(), tabStored);
    renderInventory();
  });
  $('inventory').onwheel = (e) => {
    if ($('inventory').scrollHeight > $('inventory').clientHeight) return;
    e.preventDefault();
    page += Math.sign(e.deltaY);
    renderInventory();
  };
  $('eject').onclick = () => takeOut(selected);
  $('stand').onclick = () => select(28);
  $('packRig').onclick = $('pack').onclick = () => inventoryAction([selected], false, true);
  $('storageBtn').onclick = () => togglePanel('storage');
  $('foldInventory').onclick = () => openPanel();
  $('stashBtn').onclick = () => {
    if (panel === 'inventory') return openPanel();
    if (inventoryFolded) return openPanel('inventory');
    showInventory(!!stored.length);
  };
}
function changeCollision() {
  collision = !collision;
  updateUI();
  toast(collision ? '已开启摆放避让' : '已允许物件重叠，墙体边界仍然有效');
}
function refreshPanels() {
  $('badge').textContent = stored.length || '';
  const expanded = panel === 'inventory';
  $('stashLabel').textContent = !expanded && (inventoryFolded || stored.length) ? '展开' : '收纳';
  $('stashBtn').setAttribute('aria-expanded', String(expanded));
  $('stashBtn').title = expanded ? '隐藏收纳栏 (I)' : '展开收纳栏 (I)';
  $('stashBtn').setAttribute('aria-label', $('stashBtn').title + '，已收纳 ' + stored.length + ' 件');
  $('avoid').hidden = collision || panel === 'decor';
  $('hit').checked = collision;
  $('eject').hidden = storageCategory(selected) < 0;
  $('edit').hidden = selected !== TRAY;
  $('edit').textContent = panel === 'decor' ? '完成' : '编辑';
  $('stand').hidden = byId[selected]?.type !== 'Panel';
  active('inner', selected === 55);
  active('outer', selected === 56);
  if (panel === 'inventory') renderInventory();
  if (panel === 'storage') renderStorage();
  if (panel === 'decor') renderDecor();
  if (panel === 'savePanel') renderLibrary();
  if (panel === 'list') objectList();
}
