# LUMENUI — 原生 TZ 液态玻璃组件库

LUMENUI 按 `LUMEN-UI-v3.html` 的深色液态玻璃设计重构，全部界面由原生 TZ（`ui.*`）绘制，并复用 `bin/edge-glass-white10` 的透镜玻璃管线。

所有半透明模块（侧栏、顶栏、面板、卡片、弹层、提示）与全部按钮都使用：

```tz
backdrop_refraction: 3.0,
water_profile: "lens_glass",
glass_control: <tint word>
```

tint word 的编码为 `r + g*256 + b*65536 + opacity*16777216`，`opacity` 为 0–100；令牌集中在 `lumen/tokens.tz`。

## 目录结构

| 文件 | 职责 |
| --- | --- |
| `main.tz` | State / Event / update / View 总装（13 个分区、弹层、后台 `frame_worker`） |
| `lumen/tokens.tz` | 颜色、圆角、玻璃 tint 令牌与钳制函数 |
| `lumen/surface.tz` | 背景光斑、玻璃画布、面板、分隔线、分区标题 |
| `lumen/button.tz` | 玻璃按钮族（glass / primary / sm / lg / icon / fab / disabled / loading） |
| `lumen/input.tz` | 玻璃输入框、文本域、选择器、搜索框 |
| `lumen/forms.tz` | 开关、复选、单选、步进器、滑块 |
| `lumen/selection.tz` | 分段控件、筛选/标签 chip、日期 chip |
| `lumen/status.tz` | 状态 pill、渐变进度条、GPU 圆弧环/轨道、骨架屏、空状态 |
| `lumen/data.tz` | 图标盒、渐变主卡、统计卡、信息卡、头像、列表行 |
| `lumen/navigation.tz` | 面包屑、分页、滑动标签、侧栏项 |
| `lumen/feedback.tz` | 彩色 tone 提示、Toast、Modal、Bottom Sheet、Action Sheet |
| `lumen/table.tz` | 表头、行、文本/数字/成员/状态/操作单元格 |
| `lumen/misc.tz` | 键帽、手风琴、断点行 |
| `lumen/extras.tz` | 日历单元格、时间滚轮、调色板色块、媒体封面、聊天气泡 |

## 分区

01 材质与令牌 · 02 导航 · 03 液态按钮 · 04 表单 · 05 选择 · 06 卡片与数据 · 07 状态 · 08 反馈 · 09 数据表 · 10 杂项 · 11 高级选择器（日历/范围、时间滚轮、调色板） · 12 媒体播放器（播放/进度/全屏按钮） · 13 聊天与交互（发送消息、加载更多、弹层联动）。

所有交互通过 typed Event → `update` → State → View 完成；日历支持前后月与范围选择，调色板联动 HEX 与预览，媒体与聊天为本地状态演示。

## 构建与校验

```powershell
.\bin\tz.exe check examples\LUMENUI\main.tz --json
.\bin\tz.exe build examples\LUMENUI\main.tz --release --target windows-x86_64
```

输出 `examples\LUMENUI\main.exe`；规范产物已复制到 `bin\lumen-ui-gallery.exe`。

## 依赖的底层能力

- `ui.box` / `ui.button` 的 `backdrop_refraction`、`water_profile`、`glass_control`；`shaders/blur.hlsl` 的 lens glass 分支支持无模糊内区与 tint 混合（profile > 5.5）。
- GPU SDF 圆弧（kind 5）与双色线性渐变（kind 6），用于进度环、加载弧、渐变主卡/进度条/头像。
- View 组件参数向动画/尺寸属性的静态展开（`ui_text_getter.go`）与 View 函数不参与运行时 ABI 发射。
- 首次窗口创建后的 Per-Monitor DPI 校正（`native_ui_dpi.go`），避免 125% 缩放下首帧视口与绘制比例不一致。
