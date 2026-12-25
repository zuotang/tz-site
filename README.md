# TZ Windows x86-64 Release Bundle

这个目录是可直接打包上传 GitHub Releases 的发布包，包含编译器、文档和可运行 demo。

## 2026-12-25 · Windows 编译器更新版

[下载 tz.exe](https://github.com/zuotang/tz-site/raw/main/tz.exe) · [类型和运行时规则](AI-TZ-GUIDE.md#类型检查与运行时边界) · [反馈问题](https://github.com/zuotang/tz-site/issues)

- 修复 Windows 下重复写入同一个缓存键时更新失败的问题。使用缓存的应用请重新构建。
- Linux ARM64 静态 ELF 支持超过 16 KiB 的可写状态区。内嵌资源位于状态区之后，无资源的大状态程序由系统加载时补零。
- 编译器拒绝重复字段、形参、枚举变体、按值递归结构体与不存在的标准模块。修复了 `some`、`ok`、`err` 的载荷类型检查，并支持 `let o = some(1)` 后直接匹配。
- Windows 原生程序遇到整数除零或模零时报告位置并退出 101。可静态识别的自递归和互递归在栈空间不足时报告函数名并退出 102。
- 文档补充整数回绕、移位计数、显式转换、字节切片和列表越界的行为。已编译的程序需要用新版编译器重新构建才能获得运行期诊断。

本版在 Windows 上通过 9 条反馈的复现测试，以及 8 个演示入口的类型检查和原生构建。全仓回归中有两项界面输入测试失败，完善测试的按键顺序和就绪检查后，两项均已单独复测通过。Linux 侧完成构建、静态检查和测试包交叉编译，另验证了两个 Linux 目标的样例构建。需要对照时可[下载上一版编译器](https://github.com/zuotang/tz-site/raw/13b1266afd3e1fea41247fdddf121a1b858e4428/tz.exe)。

`tz.exe` SHA-256 为 `a70ebb3bb4c18f0e418e194401e0854aa9eb252d29496b152b117d2f549cee1b`。可使用 PowerShell 的 `Get-FileHash .\tz.exe -Algorithm SHA256` 核对。

## 目录内容

| 路径 | 说明 |
| --- | --- |
| `tz.exe` | TZ 编译器（Windows x86-64，当前源码构建） |
| `AI-TZ-GUIDE.md` | 给 AI 编程助手看的 TZ 应用开发指南 |
| `TZ-ARTICLE.md` | 面向普通读者的 TZ 介绍文章 |
| `demos/` | 可运行 demo 与对应 `.tz` 源码 |

## 快速开始

```powershell
# 查看语言速查
.\tz.exe guide

# 编译一个 TZ 程序
.\tz.exe build path\to\app.tz --release --target windows-x86_64
```

构建产物默认生成在 `.tz` 源文件旁边。建议先把入口复制到临时目录再构建，避免把 exe 混进源码目录。

---

## Web / HTML 导出

### `web/lumen-ui/`

Lumen UI 的 Web/HTML 导出，直接由 `demos/lumen-ui/src/main.tz`（原始 `.tz` 源码）构建：

- 打开：`web/lumen-ui/index.html` 或 `web/lumen-ui/lumen_ui.html`
- 背景图片作为外部资源放在 `web/lumen-ui/assets/`，不内嵌进 HTML；部署时整个 `web/lumen-ui/` 目录一起上传
- 网页里点击右上角设置齿轮 → `预设 · 深空` / `预设 · 星云` / `预设 · 视频` 切换背景；`选择背景图片` 会打开浏览器文件选择器选择本地图片作为背景，`恢复默认背景` 返回默认光斑
- 重新导出：

```powershell
cd release\demos\lumen-ui\src
..\..\..	z.exe build main.tz --release --target web --external-assets ^
  --asset bg_download=assets/bg_download.jpg ^
  --asset bg_images=assets/bg_images.jpg ^
  --asset bg_video=assets/bg_video.mp4
```

生成 `main.mjs` / `main.html` 和 `assets/`，重命名为 `lumen_ui.mjs` / `lumen_ui.html` 后连同 `assets/` 放入 `web/lumen-ui/`。该版本包含分层玻璃、透镜折射与色散、过渡缓动、`ui.app` 定时器驱动动画，以及导航/表单/反馈交互。

---

### `web/paint-cards/`

这是 `demos/paint-cards/` 的 **Web 兼容版本**，可以直接在浏览器预览，用于 GitHub Pages / 静态站点：

- 打开：`web/paint-cards/paint_cards_web.html`（保持同目录 `.mjs` 一起上传/复制）
- 源码：`web/paint-cards/paint_cards_web.tz`
- 导出命令：

```powershell
cd release\web\paint-cards
..\..\tz.exe build paint_cards_web.tz --release --target web
```

说明：当前 `--target web` 只支持 Web 子集，因此这个 HTML 版本使用基础 `gfx2d` 图元近似原生 D3D11 版本的光斑/条纹效果；完整 Paint 描述表、遮罩和复杂控件仍在原生 Windows 版本中可用。

---

## Demos

### `demos/paint-cards/`

分层发光卡片材质演示：多色径向光斑、渐变描边（rim）、带遮罩的重复条纹、底部胶囊按钮。

- 运行：`demos\paint-cards\paint_cards.exe`
- 源码：`demos\paint-cards\ui_paint_cards.tz`
- 重新构建：

```powershell
.\release\tz.exe build release\demos\paint-cards\ui_paint_cards.tz --release --target windows-x86_64
```

---

### `demos/tavern/`

原生聊天界面：输入、发送、左右气泡、`scroll_reveal` 入场动画、可选头像 `mira.png`。

- 运行：`demos\tavern\ui_tavern.exe`
- 源码：`demos\tavern\ui_tavern.tz`（可选头像 `mira.png` 放在 exe 同目录）
- 重新构建：

```powershell
.\release\tz.exe build release\demos\tavern\ui_tavern.tz --release --target windows-x86_64
```

---

### `demos/particles/`

原生 GPU 粒子效果：一次性爆发、持续雪粒、目标飞行。

- 运行：`demos\particles\ui_particles.exe`
- 源码：`demos\particles\ui_particles.tz`
- 重新构建：

```powershell
.\release\tz.exe build release\demos\particles\ui_particles.tz --release --target windows-x86_64
```

---

### `demos/aura-ui-gallery/`

完整原生组件库画廊（Aura UI）。

- 运行：`demos\aura-ui-gallery\aura-ui-gallery.exe`
- 源码目录：`demos\aura-ui-gallery\src\`
  - 入口：`src\main.tz`
  - 组件：`src\aura\*.tz`
- 重新构建：

```powershell
cd release\demos\aura-ui-gallery\src
..\..\..\tz.exe build main.tz --release --target windows-x86_64
```

生成 `main.exe`，重命名回 `aura-ui-gallery.exe` 或直接运行即可。

---

### `demos/ui-foundation/`

原生控件/布局/表单/媒体组件合集。`gallery.ready.exe` 的音视频入口会打开同目录的 `music_player.exe` 与 `video_player.exe`，请保持它们在同一个目录。

- 运行：`demos\ui-foundation\gallery.ready.exe`
- 媒体播放：
  - `demos\ui-foundation\music_player.exe`
  - `demos\ui-foundation\video_player.exe`
- 示例媒体：`audio_sample.mp3`、`video_reference.mp4`
- 源码目录：`demos\ui-foundation\src\`
  - `gallery.tz`
  - `ui_audio_player.tz`
  - `ui_video_player.tz`（普通播放器入口）
  - `video_player.tz`（生成发布版 `video_player.exe` 时使用的 `LIBRARY_PREVIEW` 变体）
  - `assets/`（SVG 图标与媒体资源）
- 重新构建示例（需要把 `src\assets` 中对应资源通过 `--asset name=path` 传入，详见 `ui_foundation` 构建说明）：

```powershell
# Gallery（需要 src/assets 下全部 SVG）
cd release\demos\ui-foundation\src
$assets = Get-ChildItem .\assets -Filter *.svg | ForEach-Object { "--asset", ($_.BaseName + "=" + $_.FullName) }
..\..\..\tz.exe build gallery.tz --release --target windows-x86_64 @assets

# 音乐播放器（需要 player_* SVG）
$player = Get-ChildItem .\assets -Filter player_*.svg | ForEach-Object { "--asset", ($_.BaseName + "=" + $_.FullName) }
..\..\..\tz.exe build ui_audio_player.tz --release --target windows-x86_64 @player

# 视频播放器发布变体
..\..\..\tz.exe build video_player.tz --release --target windows-x86_64 @player
```

---

### `demos/pi-workbench/`

原生 AI 编程工作台（Pi Workbench / TZCLI）界面演示。

- 运行：`demos\pi-workbench\pi-workbench.exe`
- 源码目录：`demos\pi-workbench\src\`
  - 入口：`src\pi-workbench.tz`
  - 依赖模块：`src\*.tz`、`src\components\`、`src\tools\`
  - 示例配置：`src\config.example.txt`
- 重新构建：

```powershell
cd release\demos\pi-workbench\src
..\..\..\tz.exe build pi-workbench.tz --release --target windows-x86_64 --gpu
```

---

### `demos/spider-ui/`

Mechanical Walker / 机械蜘蛛原生 GPU 演示：可交互蜘蛛步态、丝线、主题与速度控制，使用 `mechanical_spider.tz` 模块。

- 运行：`demos\spider-ui\mechanical_walker.exe`
- 源码：
  - `demos\spider-ui\demo.tz`（入口）
  - `demos\spider-ui\mechanical_spider.tz`（可复用组件）
  - `demos\spider-ui\README.md`
- 重新构建：

```powershell
cd release\demos\spider-ui
..\..\tz.exe build demo.tz --release --target windows-x86_64
```

生成 `demo.exe`，可重命名为 `mechanical_walker.exe`。

---

### `demos/lumen-ui/`

Lumen UI 原生组件画廊：玻璃质感、按钮、表单、表格、状态、反馈和扩展组件。

- 运行：`demos\lumen-ui\lumen-ui-gallery.exe`
- 源码目录：`demos\lumen-ui\src\`
  - 入口：`src\main.tz`
  - 组件：`src\lumen\*.tz`
  - 背景资源：`srcssetsg_download.jpg`、`srcssetsg_images.jpg`
- 重新构建：

```powershell
cd release\demos\lumen-ui\src
..\..\..	z.exe build main.tz --release --target windows-x86_64 ^
  --asset bg_download=assets/bg_download.jpg ^
  --asset bg_images=assets/bg_images.jpg ^
  --asset bg_video=assets/bg_video.mp4
```

生成 `main.exe`，重命名为 `lumen-ui-gallery.exe` 或直接运行。设置页中可使用“预设 · 深空 / 星云”，原生版也保留“选择背景图片”文件选择器。

---

## 备注

- 编译器 `tz.exe` 是 Windows x86-64 可执行文件。
- 图形界面默认使用 D3D11（硬件 → WARP）；`--ui=terminal` 可导出终端界面（取决于应用是否只使用终端后端支持的能力）。
- 更多语言/API 信息：

```powershell
.\tz.exe guide
.\tz.exe api ui.box --json
.\tz.exe api --search "gfx2d" --json
```

- 打包或分发前可自行重新运行 `tz.exe` 构建源码，确认产物与当前机器环境一致。
