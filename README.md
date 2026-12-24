<p align="center">
  <img src="docs/readme/701-lab.png" alt="701 LAB · Interactive 3D Laboratory" width="100%">
</p>

<p align="center">
  <strong>ONE LAB. INFINITE LAYOUTS.</strong><br>
  78 件物品 · 双轨设备 · 自定义沙盘
</p>

<p align="center">
  <a href="#浏览器离线版"><img src="docs/readme/offline.png" width="148" alt="浏览器离线版"></a>&nbsp; <a href="#ue5-原生工程"><img src="docs/readme/ue5.png" width="148" alt="UE5 原生工程"></a>
</p>

![浏览器全景。中央是实验沙盘，两侧为工位，顶部双轨悬挂着机械臂和测量平台。](docs/readme/overview.png)

<details>
<summary><strong>14 秒操作演示</strong> · GIF，约 7 MB</summary>

![拖出桌边座椅，沿轨移动并降低机械臂，把矩形沙盘改成 L 形，最后查看布局俯视图。](docs/readme/701-lab.gif)

</details>

**源码公开，限非商业使用。** 分发或提供托管服务时，须[共享对应项目源码](LICENSE)并保留[第三方许可](THIRD_PARTY_NOTICES.md)。场地布局可辨认，详见[隐私说明](docs/PRIVACY.md)。

[网页源码](web/src/) · [UE5 源码](ue5/Source/) · [示例布局](examples/) · [贡献指南](CONTRIBUTING.md)

## 快速上手

### 浏览器离线版

1. 打开 [701-Lab.html](701-Lab.html) 文件页，下载原始文件（约 21.6 MB）。模型和纹理已内嵌。
2. 用开启图形加速的桌面版 Edge 或 Chrome 打开文件。无需安装 UE5 或启动服务器。
3. 按 <kbd>1</kbd> 回到全景，按住右键环视，用 <kbd>WASD</kbd> 移动。试着从桌下拖出一把椅子，用滚轮调整朝向。

### UE5 原生工程

1. 通过 **Code → Download ZIP** 下载并解压完整仓库，或用 Git 克隆项目。在 Windows x64 上配置 Unreal Engine 5.9、C++ 工具链和 Windows SDK。
2. 双击 `ue5/Play.cmd`。首次运行时，脚本会自动编译缺少的模块。
3. 要编辑关卡和材质，编译后打开 `ue5/Lab701Live.uproject`。自定义引擎路径与构建步骤见 [UE5 使用手册](docs/ue5.md)。

<details>
<summary>两个版本怎么选？</summary>

两端都能摆放物品、控制双轨、修改沙盘和交换布局。

| 对比项 | 浏览器离线版 | UE5 原生工程 |
| --- | --- | --- |
| 适合 | 快速试摆、导出可交互的单文件网页 | 编辑关卡、材质与交互，调整灯光 |
| 画面 | WebGL 2、预计算间接光和动态阴影 | Lumen 和虚拟阴影贴图 |
| 快速存档 | 当前浏览器的本地存储 | `ue5/Saved/` |

浏览器需要支持 WebP、解压缩流和 JavaScript。帧率偏低时可在「帮助」中选择「流畅」。UE5 版需要支持 DX12 和 Shader Model 6 的显卡。硬件光追和路径追踪对显卡和驱动有额外要求。

</details>

## 试一套新布局

| 移动双轨设备 | 预览布局方案 |
| --- | --- |
| ![内轨机械臂和外轨测量平台，底部为行程和升降控制。](docs/readme/rails.png) | ![布局库中的机械臂实验区，俯视图以橙色标出沙盘位置。](docs/readme/library.png) |
| 按 <kbd>3</kbd> 沿轨拖动机械臂，按住 <kbd>Shift</kbd> 上下拖动可升降。 | 按 <kbd>K</kbd> 导入布局，先核对俯视图，再点「应用布局」。 |

### 给沙盘留一条通道

导入「机械臂实验区」，按 <kbd>B</kbd> 打开「装修」，点「定位」。向里拖动 L 形沙盘的内角，再从俯视图查看通道。

![网页中的 L 形黑铝框沙盘。拖动右侧俯视图中的圆点，可改变沙盘轮廓。](docs/readme/sand.png)

| 轮廓 | 示例文件 | 沙盘尺寸与边框 |
| :---: | --- | --- |
| <img src="docs/readme/l-shape.png" alt="L 形" width="64"> | [机械臂实验区](examples/机械臂实验区.json) | 147.5 × 93 cm<br>黑铝边框 |
| <img src="docs/readme/rectangle.png" alt="矩形" width="64"> | [矩形沙盘](examples/矩形沙盘.json) | 150 × 93 cm<br>榉木边框 |

每个场景支持一张沙盘。可选矩形、椭圆、L 形或六边形，点边上的加号可增加顶点。支持 3 至 48 个顶点。

## 保存与交换布局

- **保留多个方案**　按 <kbd>K</kbd> 选择「收藏当前」并命名。按 <kbd>F5</kbd> 快速保存，按 <kbd>F9</kbd> 读取。
- **从浏览器转到 UE5**　在布局库选择「导出当前」，在同版 UE5 场景中导入 JSON 并应用。反向操作相同。
- **交给只有浏览器的同事**　在网页版布局库选择「导出单文件 HTML」。对方打开后就能继续调整。

布局 JSON 只记录位置、朝向、从属关系、收纳、双轨和沙盘参数。单文件 HTML 还包含网页程序与场景资源。重要方案建议另存 JSON，详见[布局交换格式](docs/layout-format.md)。

<details>
<summary>常用快捷键</summary>

| 任务 | 操作 |
| --- | --- |
| 观察场景 | 右键环视，WASD 移动，Q / E 升降，1 回到全景 |
| 布置工位 | 左键拖动，滚轮旋转，方向键微调，V 切换避让 |
| 轨道设备 | 3 查看机械臂，空格切换内外轨，G 跟随，L 显示轨迹 |
| 修改沙盘 | B 打开装修面板，拖动圆点调整轮廓，单击数值输入尺寸 |
| 临时收纳 | T 收起选中物品，I 取回，M 查看储物区 |
| 调整布局 | Ctrl + Z 撤销，Ctrl + Y 重做，R 让选中物品归位 |
| 画面与帮助 | H 隐藏界面，F1 查看帮助 |

</details>

<details>
<summary>工程结构与构建</summary>

| 目录 | 内容 |
| --- | --- |
| `web/src/` | 渲染、交互、轮廓编辑和布局库 |
| `web/assets/` | 网格、纹理、光照与拾取数据 |
| `ue5/` | C++ 源码、关卡、材质和启动脚本 |
| `examples/` | 网页与 UE5 通用的示例布局 |
| `scripts/` 和 `tests/` | 构建、交互测试和发布检查 |

直接使用网页无需构建。从源码构建网页需要 Python 3.10 及以上版本。运行测试还需要 Node.js 22、浏览器和开发依赖。

```powershell
python scripts/build.py
npm ci --ignore-scripts
npm test
python scripts/release.py --check
```

如需提交修改，请在独立分支上开发，向 `main` 发起 PR，由维护者审核合并。

UE5 原生检查使用 `ue5/Test.cmd`。更多说明见[贡献指南](CONTRIBUTING.md)。

</details>

## 贡献者

[So1wyn](https://github.com/So1wyn) · [OpenAI Codex](https://openai.com/codex/)

## 适用范围与许可

场景用于空间规划和演示。尺寸、轨道行程和碰撞范围未按现场实测标定。机械臂关节保持原姿态，沙盘不模拟砂粒挖掘与堆积。

本项目采用[非商业使用与源码共享许可](LICENSE)，仅允许非商业用途。分发原版、修改版或提供网络托管服务时，须保留署名和许可，标明修改内容与日期，并按相同条件向接收者和服务使用者免费提供受许可部分的对应完整可编辑源码、修改过的项目资源和构建说明。

第三方软件和素材保留[各自的许可](THIRD_PARTY_NOTICES.md)。仅分享用户自己的布局参数，无需附带程序。分享版已替换实拍纹理，仍保留 701 名称与设备布局。转发前请查看[隐私说明](docs/PRIVACY.md)。
