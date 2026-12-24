const ranges = [
  [35, 600],
  [35, 440],
  [30, 125],
  [8, 24],
];
let planDrag = null,
  planTransform;
function changeTray(fn, recenter = true) {
  if (!visible(TRAY)) return false;
  const t = structuredClone(tray);
  fn(t);
  if (setTray(t, recenter)) return true;
  if (!planDrag) toast('尺寸、轮廓或空位受限，请调整位置或形状');
  return false;
}
const measures = () => [...dimensions(tray.ring).size, tray.height, tray.depth];
function setMeasure(i, value) {
  const [min, max] = ranges[i];
  if (!Number.isFinite(value) || value < min || value > max) {
    toast('可输入 ' + min + ' – ' + max + ' cm');
    renderDecor();
    return;
  }
  value = Math.round(value * 10) / 10;
  const size = measures()[i];
  changeTray((t) => {
    if (i < 2) t.ring.forEach((p) => (p[i] *= value / size));
    else if (i === 2) t.height = value;
    else t.depth = value;
  });
  renderDecor();
}
function editPointRemove() {
  if (!visible(TRAY)) return;
  if (vertexIndex < 0) return toast('请先选择一个顶点');
  if (tray.ring.length <= 3) return toast('至少保留三个顶点');
  transactionFor(() => {
    if (changeTray((t) => t.ring.splice(vertexIndex, 1))) vertexIndex = -1;
  });
}
function planTransformNow() {
  const { width: w, height: h } = $('plan').getBoundingClientRect(),
    {
      center: [x, y],
      size: [a, b],
    } = dimensions(tray.ring);
  const scale = Math.max(0.01, Math.min((w - 45) / a, (h - 36) / b));
  return { scale, ox: w / 2 - x * scale, oy: h / 2 - y * scale };
}
function renderPlan() {
  if (!visible(TRAY) || panel !== 'decor') return;
  const svg = $('plan'),
    q = tray.ring;
  planTransform = planDrag?.transform || planTransformNow();
  const { scale, ox, oy } = planTransform;
  const sp = scale * (scale < 0.44 ? 50 : scale < 1 ? 25 : scale < 2 ? 10 : 5);
  svg.style.backgroundSize = sp + 'px ' + sp + 'px';
  svg.style.backgroundPosition = ox + 'px ' + oy + 'px';
  const points = q.map(([x, y]) => [ox + x * scale, oy + y * scale]);
  let html =
    '<polygon fill="#295097db" stroke="' +
    (planDrag?.bad ? '#ffae50' : '#91baff') +
    '" stroke-width="2" points="' +
    points.join(' ') +
    '"/>';
  points.forEach(([x, y], i) => {
    const a = points[(i + 1) % q.length];
    if (points.length < 48 && Math.hypot(a[0] - x, a[1] - y) > 22) {
      html +=
        '<g transform="translate(' +
        (a[0] + x) / 2 +
        ' ' +
        (a[1] + y) / 2 +
        ')" class="plus" data-insert="' +
        i +
        '"><rect width="14" height="14" x="-7" y="-7" fill="#f2f6ff"/><path d="M-4 0H4M0 -4V4" stroke="#10182b" stroke-width="2"/></g>';
    }
  });
  points.forEach(([x, y], i) => {
    const c = i === vertexIndex ? '#ffb350' : '#a3c5ff';
    html +=
      '<g data-point="' +
      i +
      '" transform="translate(' +
      x +
      ' ' +
      y +
      ')"><circle r="9" fill="transparent"/><circle r="' +
      (q.length > 16 ? 3.6 : 5.6) +
      '" stroke="' +
      c +
      '" stroke-width="2.4" fill="#254586"/><circle r="1.8" fill="' +
      c +
      '"/></g>';
  });
  svg.innerHTML = html;
  $('planDetail').textContent =
    q.length +
    ' 个顶点　' +
    dimensions(q)
      .size.map((v) => v.toFixed(1))
      .join(' × ') +
    ' cm';
  $('planNote').textContent = planDrag?.bad
    ? '轮廓无效，保留上一次有效位置'
    : planDrag
      ? 'X　' + q[vertexIndex][0].toFixed(1) + '　Y　' + q[vertexIndex][1].toFixed(1) + ' cm'
      : '拖动圆点改形　·　点边上 + 添加顶点';
}
function renderDecor() {
  const has = visible(TRAY);
  if (!has) {
    vertexIndex = -1;
    largePlan = false;
  }
  if (tray && vertexIndex >= tray.ring.length) vertexIndex = -1;
  document.body.classList.toggle('big', largePlan);
  $('noTray').hidden = has;
  $('trayForm').hidden = !has;
  for (const id of ['locateTray', 'finish', 'removeTray']) $(id).hidden = !has;
  $('hintTray').textContent = tray
    ? '已收纳沙盘，保留了位置、尺寸和轮廓'
    : '添加实验用砂台，拖动顶点或输入厘米数调整大小。';
  $('addTray').textContent = tray ? '取回沙盘并编辑' : '＋　放置实验沙盘';
  $('area').textContent = has ? (areaCM(tray.ring) / 10000).toFixed(2) + ' m²' : '';
  $('clearance').textContent = '避让 ' + (collision ? '开' : '关');
  active('clearance', collision);
  if (!has) return;
  $('finish').textContent = tray.finish ? '边框 黑铝' : '边框 榉木';
  measures().forEach((v, i) => {
    $('slider' + i).value = v;
    if (document.activeElement !== $('value' + i)) $('value' + i).value = v.toFixed(1);
  });
  active('snap', snapGrid);
  active('zoomPlan', largePlan);
  $('zoomPlan').textContent = largePlan ? '缩小' : '放大';
  renderPlan();
}
function decorButtons() {
  $('design').onclick = $('edit').onclick = () => togglePanel('decor');
  $('locateTray').onclick = focusTray;
  $('addTray').onclick = addTray;
  $('presets').innerHTML = ['矩形', '椭圆', 'L 形', '六边形'].map((x, i) => button(x, i)).join('');
  bind($('presets'), (key) =>
    transactionFor(() => {
      if (changeTray((t) => (t.ring = preset(+key, ...dimensions(t.ring).size)))) vertexIndex = -1;
    })
  );
  $('measure').innerHTML = ['长', '宽', '台高', '框深']
    .map(
      (v, i) =>
        '<div class="dim">' +
        v +
        '<input type="range" aria-label="' +
        v +
        '" min="' +
        ranges[i][0] +
        '" max="' +
        ranges[i][1] +
        '" step="0.1" id="slider' +
        i +
        '">' +
        button('−', '-' + i) +
        '<label><input type="text" id="value' +
        i +
        '" inputmode="decimal" aria-label="' +
        v +
        '厘米">cm</label>' +
        button('＋', '+' + i) +
        '</div>'
    )
    .join('');
  bind($('measure'), (key) => {
    const i = +key[1];
    transactionFor(() => setMeasure(i, measures()[i] + (key[0] === '+' ? 1 : -1)));
  });
  for (let i = 0; i < 4; i++) {
    const range = $('slider' + i),
      input = $('value' + i);
    range.oninput = () => {
      begin();
      setMeasure(i, +range.value);
    };
    range.onchange = () => commit();
    range.onpointerup = () => range.blur();
    input.onfocus = () => input.select();
    input.onkeydown = (e) => {
      if (e.key === 'Enter') {
        const v = Number(input.value);
        input.blur();
        transactionFor(() => setMeasure(i, v));
      }
      if (e.key === 'Escape') input.blur();
      e.stopPropagation();
    };
    input.onblur = () => {
      if (tray) input.value = measures()[i].toFixed(1);
    };
  }
  $('finish').onclick = () => transactionFor(() => changeTray((t) => (t.finish = 1 - t.finish)));
  $('clearance').onclick = $('avoid').onclick = changeCollision;
  $('removeTray').onclick = () =>
    transactionFor(() => {
      tray = null;
      layout[TRAY] = { ...base[TRAY], p: base[TRAY].p.clone() };
      apply();
    });
  $('snap').onclick = () => {
    snapGrid = !snapGrid;
    renderDecor();
  };
  $('zoomPlan').onclick = $('finishPlan').onclick = () => {
    largePlan = !largePlan;
    renderDecor();
  };
  $('delPt').onclick = editPointRemove;
  const svg = $('plan');
  new ResizeObserver(renderPlan).observe(svg);
  svg.onpointerdown = (e) => {
    const h = e.target.closest('g');
    if (!h || planDrag) return;
    e.preventDefault();
    begin();
    if (h.hasAttribute('data-insert')) {
      const i = Number(h.dataset.insert);
      if (!changeTray((t) => t.ring.splice(i + 1, 0, add2(t.ring[i], edge(t.ring, i), 0.5)))) {
        commit();
        return;
      }
      vertexIndex = i + 1;
    } else vertexIndex = Number(h.dataset.point);
    planDrag = { id: e.pointerId, transform: planTransform };
    svg.setPointerCapture(e.pointerId);
    renderPlan();
  };
  svg.onpointermove = (e) => {
    if (planDrag?.id !== e.pointerId) return;
    const box = svg.getBoundingClientRect(),
      { ox, oy, scale } = planTransform,
      step = snapGrid ? 5 : 0.1;
    const next = [e.clientX - box.left - ox, e.clientY - box.top - oy].map((u) =>
      precise(Math.round(u / scale / step) * step)
    );
    planDrag.bad = !changeTray((t) => (t.ring[vertexIndex] = next), false);
    renderDecor();
  };
  svg.onlostpointercapture = () => {
    if (!planDrag) return;
    planDrag = null;
    if (tray) setTray(structuredClone(tray));
    commit();
  };
}
