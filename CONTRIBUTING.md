# 参与 701 LAB

欢迎提交问题、改进文档或修改代码。请先阅读 [项目许可](LICENSE)和[第三方说明](THIRD_PARTY_NOTICES.md)。只提交有权按相应条款分享的内容，并注明改动和日期。

## 从问题到合并

1. **说明目标。** 较大的修改先开 Issue，写清楚遇到的问题和预期效果。修改同一张图或动图前，先跟其他参与者确认分工。
2. **开独立分支。** 没有写权限时，先在 GitHub 上点 **Fork**，在自己的副本中创建分支。从最新的 `main` 开始，一条分支只处理一个问题。分支名可用 `docs/update-guide`、`fix/layout-caption` 或 `feat/tray-editor`。
3. **检查差异。** 只暂存本次需要的文件，提交前查看 `git diff --cached`。素材请按[素材检查清单](docs/readme/ASSETS.md)逐项核对。
4. **提 Pull Request。** 目标仓库选 `So1wyn/701-Lab`，目标分支选 `main`。说明改了什么、怎样验证、还有哪些未验证项。未完成时先开 Draft PR。有关联 Issue 时在描述中写 `Closes #编号`。
5. **等维护者审核。** 根据意见在原分支继续提交。作者不自行批准或合并。维护者确认最新提交、相关检查和讨论均已处理后，再执行 Squash and merge。

请勿直接向 `main` 推送，勿强推或删除主分支。

## 示例

下面假设 `origin` 指向你的仓库副本，并已通过 **Sync fork** 同步主分支。未提交的本地修改请先另行保存。

```bash
git switch main
git pull --ff-only
git switch -c docs/update-guide
```

修改文件并检查预览后，再提交选定的改动。

```bash
git add README.md
git diff --cached
git commit -m "docs: clarify offline setup"
git push -u origin docs/update-guide
```

在 GitHub 选择 Compare & pull request，核对变更列表和目标分支，再填写 PR 模板。首次提交时，请再次核对目标仓库和分支。

## 修改网页

- 编辑 `web/src`。源文件按 `scripts/build.py` 中的顺序合并到私有作用域。生成的 `701-Lab.html` 应与源码一起更新。
- `layout.js` 处理快照、历史、旧格式和单位转换。`model.js` 处理几何拾取、父子移动、碰撞与轨道。`inventory.js` 处理收纳和空位查找。
- `tray.js` 校验轮廓，`tray-mesh.js` 生成三维模型，`editor.js` 处理平面编辑。`render.js` 和 `trace.js` 管理实时和静帧画面。
- `app.js` 处理输入与启动。`panels.js` 和 `library.js` 处理物件及布局面板。`index.html` 与 `ui.css` 组织页面。保持离线可用，新增运行时依赖需一并提供许可。
- `web/assets` 是网页构建输入。网格和拾取边界互相对应。更换网格时同步更新 `geometry.json`、`mesh.bin.gz`、`picking.gz` 及相关材质和光照数据。仓库使用现成的场景资源，未附拍摄、扫描和 Blender 重建工作区。

## 修改 UE5

按 [UE5 手册](docs/ue5.md) 编译。保留物件编号、父子关系、轨道顺序和单位。若修改[布局格式](docs/layout-format.md)，同步更新 C++、JavaScript、示例与两个方向的读写测试。布局文件只承载数据。

## 检查改动

```powershell
npm ci --ignore-scripts
npx prettier --check "web/src/*.{js,css,html}" tests/offline.cjs
python scripts/build.py
npm test
python scripts/release.py --check
```

首页修改需验证两个入口、折叠内容、图片与动图，检查手机和桌面排版，并按[素材检查清单](docs/readme/ASSETS.md)核对隐私。

离线测试会实际点击界面、拖动物体、读写布局、重新打开导出的网页，并检查是否发生网络请求。截图和下载文件位于 `.qa`。UE5 修改另需运行 `.\ue5\Test.cmd`。若无法运行某一端的测试，请在变更说明中写清楚。

## 发布前

本目录适用于分享版。更换纹理、网格、截图或 UE 资源时先复核完整文件，参见[隐私说明](docs/PRIVACY.md)。通过复核后仅更新 [资源清单](scripts/checked-assets.json) 中对应文件的 SHA-256。不要将其他版本的整套资源、存档或本机设置混入本目录。

1. 检查 `git status` 和文件差异，去除个人存档、设备令牌、绝对路径、引擎文件、SDK、编译缓存和参考原图。UE 编辑器可能会自动写入配置文件。
2. 用 `python scripts/release.py` 生成并复核发布包。新增文件要核对发布脚本的收录范围。
3. 受项目许可的改动保留相同条款、署名和变更记录。提供二进制或托管服务时向接收者提供对应源码、项目资源和构建说明。保留第三方组件的各自许可。
