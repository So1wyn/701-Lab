const libraryKey = '701.lab.favorites.v1';
let favorites = [],
  libraryPage = 0,
  preview = null;
const shortName = (s) =>
  Array.from(
    String(s || '')
      .replace(/[\u0000-\u001f\u007f\u202a-\u202e\u2066-\u2069\\/|<>":*?]/g, '')
      .trim()
  )
    .slice(0, 24)
    .join('');
function dateText(date) {
  const d = new Date(date),
    two = (n) => ('0' + n).slice(-2);
  return (
    two(d.getMonth() + 1) + '/' + two(d.getDate()) + ' ' + two(d.getHours()) + ':' + two(d.getMinutes())
  );
}
function readLibrary() {
  try {
    const text = localStorage.getItem(libraryKey);
    const data = text ? JSON.parse(text) : [];
    if (!Array.isArray(data)) throw Error();
    favorites = data.map((item) => ({
      title: shortName(item.title),
      when: +item.when,
      state: validated(item.state),
    }));
  } catch {
    toast('无法读取浏览器收藏，请使用 JSON 备份');
  }
}
function drawMap(state) {
  const a = state.units,
    hidden = state.inventory.map(Math.abs),
    t = readTray(state.sand),
    show = t && !hidden.includes(TRAY);
  const U = (x) => x + 405,
    W = (z) => 757.5 - z;
  let html =
    '<rect x="41" y="18" width="788" height="503" fill="none" stroke="#7b90b8" stroke-width="3"/>';
  for (const track of tracks)
    html +=
      '<polygon points="' +
      track.arr.map((p) => U(p.x * 100) + ',' + W(p.z * 100)).join(' ') +
      '" stroke="#40577c" stroke-width="2.5" stroke-dasharray="10 9" fill="none"/>';
  for (const k of mobileIds) {
    if (hidden.includes(k) || k === TRAY) continue;
    const j = k * 5,
      unit = byId[k],
      x = a[j],
      z = a[j + 1],
      deg = a[j + 3];
    if (isRig(k)) {
      const r = k - 55,
        tr = tracks[r],
        p = tr
          .at(a[750 + 2 * r] / 100)
          .sub(tr.origin)
          .add(base[k].p);
      html +=
        '<circle cx="' +
        U(p.x * 100) +
        '" cy="' +
        W(p.z * 100) +
        '" r="10" stroke-width="8" stroke="#3c65ff" fill="white"/>';
    } else if (a[j + 4] >= 0) html += '<circle cx="' + U(x) + '" cy="' + W(z) + '" r="5" fill="white"/>';
    else {
      const hx = unit.h.x * 94,
        hz = unit.h.z * 94,
        c = unit.type === 'Desk' || unit.type === 'Cabinet';
      html +=
        '<rect transform="translate(' +
        U(x) +
        ' ' +
        W(z) +
        ') rotate(' +
        -deg +
        ')" x="' +
        -hx +
        '" y="' +
        -hz +
        '" width="' +
        2 * hx +
        '" height="' +
        2 * hz +
        '" fill="' +
        (c ? '#294584' : '#101c36') +
        '" stroke="' +
        (c ? '#8db5ff' : '#a7b7cf') +
        '" stroke-width="3"/>';
    }
  }
  if (show)
    html +=
      '<polygon points="' +
      t.ring
        .map((v) => {
          const [x, z] = worldPoint(v, a[725], a[726], a[728] * rad);
          return U(x) + ',' + W(z);
        })
        .join(' ') +
      '" fill="#d7872c88" stroke="#ffb350" stroke-width="7"/>';
  $('map').innerHTML = html;
  const count = mobileIds.length - (t ? 0 : 1) - hidden.length;
  $('summary').innerHTML =
    '<div class="row"><span><small>场景中</small><b>' +
    count +
    '</b></span><span><small>已收纳</small><b>' +
    hidden.length +
    '</b></span></div><hr><p>' +
    (show ? '▮　实验沙盘' : t ? '沙盘已收纳' : '未放置沙盘') +
    '</p>' +
    (t
      ? '<div class="warn">' +
        dimensions(t.ring)
          .size.map((x) => x.toFixed(1))
          .join(' × ') +
        ' cm</div><small>' +
        t.ring.length +
        ' 个顶点　' +
        (areaCM(t.ring) / 10000).toFixed(2) +
        ' m²</small>'
      : '<small>按 B 进入装修</small>');
}
function renderLibrary() {
  drawMap(preview?.state || snapshot());
  $('which').innerHTML = preview
    ? '<span class="warn">预览</span><strong>' +
      elText(preview.title) +
      '</strong>' +
      button('返回当前', 'back')
    : '<strong>当前布局</strong><small>实时俯视图</small>';
  $('favorite').innerHTML = preview ? '应用布局' : svg('star') + '收藏当前';
  $('exportPos').innerHTML = preview ? svg('star') + '收藏副本' : svg('upload') + '导出当前';
  $('importPos').innerHTML = preview ? svg('upload') + '导出预览' : svg('download') + '导入文件';
  $('exportWeb').innerHTML = svg('download') + (preview ? '导出预览为 HTML' : '导出单文件 HTML');
  $('favoritesTitle').textContent = '我的收藏　' + favorites.length;
  const pages = Math.max(1, Math.ceil(favorites.length / 4));
  libraryPage = clamp(libraryPage, 0, pages - 1);
  let html = '';
  favorites.slice(libraryPage * 4, libraryPage * 4 + 4).forEach((record, i) => {
    const k = libraryPage * 4 + i,
      active = preview === record;
    html +=
      '<div class="entry ' +
      (active ? 'chosen' : '') +
      '">' +
      button(svg('star') + '<span>' + elText(record.title) + '</span>', k) +
      '<time>' +
      dateText(record.when) +
      '</time>' +
      button(active ? '返回' : '预览', k) +
      button(svg('close'), 'del' + k, 'title="移除这份收藏"') +
      '</div>';
  });
  $('favorites').innerHTML =
    html ||
    '<div class="empty"><strong>还没有收藏的布局</strong><p>给方案起个名字，随时可以切换回来</p></div>';
  $('pages').innerHTML =
    pages > 1
      ? '<div class="row pager">' +
        button('上一页', 'prev', libraryPage ? '' : 'disabled') +
        (libraryPage + 1) +
        ' / ' +
        pages +
        button('下一页', 'next', libraryPage + 1 < pages ? '' : 'disabled') +
        '</div>'
      : '<p>' +
        (preview
          ? '当前只在预览，应用后可按 Ctrl + Z 撤销'
          : '分享导出的 JSON，对方可在 UE5 或网页中导入') +
        '</p>';
}
function saveLibrary(next) {
  try {
    localStorage.setItem(libraryKey, JSON.stringify(next));
    favorites = next;
    preview = null;
    renderLibrary();
    return true;
  } catch {
    toast('浏览器存储已满或受限，请导出布局文件');
    return false;
  }
}
function askName() {
  $('nameTitle').textContent = preview ? '收藏预览方案' : '收藏当前布局';
  $('title').value =
    preview?.title || '方案 ' + dateText(Date.now()).replace('/', '-').replace(':', '.');
  $('title').setCustomValidity('');
  $('naming').showModal();
  $('title').select();
}
function exportJSON() {
  const name =
    preview?.title || '701-布局-' + new Date().toISOString().replace(/[-:.]/g, '').slice(0, 15);
  const state = preview?.state || snapshot();
  download(JSON.stringify({ ...state, title: name }), 'application/json;charset=utf-8', name + '.json');
}
function libraryButtons() {
  $('favorite').onclick = () =>
    preview ? loadLayout(preview.state, '已应用布局 · Ctrl + Z 撤销') : askName();
  $('exportPos').onclick = () => (preview ? askName() : exportJSON());
  $('importPos').onclick = () => (preview ? exportJSON() : $('file').click());
  $('exportWeb').onclick = exportWeb;
  $('cancelName').onclick = () => $('naming').close();
  $('title').oninput = () => $('title').setCustomValidity('');
  $('nameForm').onsubmit = (e) => {
    e.preventDefault();
    const name = shortName($('title').value);
    if (!name || name !== $('title').value.trim()) {
      $('title').setCustomValidity('请输入有效名称，避开文件名特殊字符');
      $('title').reportValidity();
      return;
    }
    $('naming').close();
    libraryPage = 0;
    if (
      saveLibrary([{ title: name, when: Date.now(), state: preview?.state || snapshot() }, ...favorites])
    )
      toast('已加入收藏 · 可预览或导出');
  };
  bind($('which'), () => {
    preview = null;
    renderLibrary();
  });
  bind($('favorites'), (key) => {
    if (key.startsWith('del')) {
      const i = +key.slice(3);
      if (confirm('从本机移除收藏“' + favorites[i].title + '”？'))
        saveLibrary(favorites.filter((v, j) => i !== j));
    } else {
      const record = favorites[+key];
      preview = preview === record ? null : record;
      renderLibrary();
    }
  });
  bind($('pages'), (op) => {
    libraryPage += op === 'next' ? 1 : -1;
    renderLibrary();
  });
  $('refresh').onclick = () => {
    readLibrary();
    preview = null;
    renderLibrary();
  };
  $('savePanel').onwheel = (e) => {
    if (favorites.length <= 4 || $('savePanel').scrollHeight > $('savePanel').clientHeight) return;
    e.preventDefault();
    libraryPage += Math.sign(e.deltaY);
    renderLibrary();
  };
  $('file').onchange = async () => {
    const f = $('file').files[0];
    $('file').value = '';
    if (!f) return;
    try {
      if (f.size > 131072) throw Error();
      const data = JSON.parse(await f.text()),
        state = validated(data);
      preview = {
        title:
          shortName(typeof data.title === 'string' ? data.title : '') ||
          shortName(f.name.replace(/\.json$/i, '')) ||
          '外部布局',
        state,
      };
      renderLibrary();
      toast('已载入预览 · 点击应用后切换场景');
    } catch {
      preview = null;
      renderLibrary();
      toast('无效或不兼容的布局，当前场景未改变');
    }
  };
}
