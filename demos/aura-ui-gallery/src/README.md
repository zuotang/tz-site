# AURAUI — Aura Design System for TZ

AURAUI 是依据 `bin/ui2.html` 的 Aura 设计系统整理出的原生 TZ UI 组件库。
所有组件由 TZ 自绘 `ui.*` 原语组成，不依赖 HTML、WebView 或 Go UI。
交互仍然遵循 `State -> Event -> Update -> View`，组件只读取值并发出 typed Event。

## 目录

```text
examples/AURAUI/
  main.tz                   可运行组件画廊（对应 ui2.html 10 个章节）
  aura/motion.tz            原生粒子动画（action_spark / celebrate）
  aura/
    tokens.tz               颜色/圆角/尺寸令牌常量与校验辅助
    surface.tz              页面画布、卡片、面板、标题、分隔线
    button.tz               Button 组件：Primary/Glass/Soft/Ghost/Danger/Small/Large/Icon/Tool/GhostIcon/Clear/CancelBlock/FAB
    input.tz                Input 组件：Input/Textarea/Select/Search/Field（含浮动标签/错误态）
    forms.tz                Switch/Checkbox/Radio/Stepper/Slider（表单非输入控件）
    selection.tz            segmented/filter chip/tag chip/date strip
    status.tz               badge/progress/ring/spinner/skeleton/empty
    data.tz                 hero/stat/info card、头像、列表行
    navigation.tz           breadcrumb/pager/tabs/sidebar item
    feedback.tz             alert/toast/tooltip/tooltip_button/modal/bottom sheet/action sheet
    table.tz                固定列宽、横向可滚动的数据表 + crew_cell/status_cell/menu_cell 单元格
    misc.tz                 kbd/swatch card/accordion/breakpoint row
```

## 构建与运行

从仓库根目录执行：

```powershell
.\bin\tz.exe build examples/AURAUI/main.tz --release --target windows-x86_64
.\examples\AURAUI\main.exe
```

规范构建产物已放入 `bin/aura-ui-gallery.exe`（源码改动后重新构建并复制）。
画廊默认使用浅色主题，顶栏按钮切换深色主题；窗口宽度跨过阈值时在侧栏与抽屉导航间切换。
侧栏切换 10 个分类；FAB、Modal、Bottom Sheet、Action Sheet、Toast 都由 State 驱动。

## 在应用中使用

每个组件族都是**独立模块文件**，可按需单独 `import`，不必引入整个库。依赖是单向无环的：
`tokens` ← 所有模块；`button` ← `input`/`feedback`/`table`；`status` ← `data`/`table`；
`data`/`button` ← `feedback`/`table`。只引用 `aura.button` 不会拖入 table/feedback 等无关模块。

把 `examples/AURAUI/aura/` 复制到项目目录，或把项目入口放在 `examples/AURAUI/` 下，然后按需导入：

```tz
import std.ui
import aura.tokens as tokens
import aura.surface as surface
import aura.button as button
import aura.forms as forms
import aura.selection as selection
import aura.status as status
import aura.data as data
import aura.navigation as navigation
import aura.feedback as feedback
import aura.table as table
import aura.misc as misc

enum Event { submit, toggle_switch, pick_date(i64), nav(i64), close_modal }

pure fn view(state: State) -> View {
    return surface.canvas(content: ui.scroll(width: Size.fill, height: Size.fill, axis: "vertical",
        child: ui.column(width: Size.fill, gap: 18.0, padding: ui.insets_all(22.0), children: [
            surface.section(index: "01", title: "示例"),
            surface.panel(title: "FORM", children: [
                forms.field(label: "名称", value: state.name, placeholder: "请输入名称",
                    hint: "Enter 提交", error: state.error, changed: Event.edit_name, submit: Event.submit),
                forms.sliding_toggle(label: "自动同步", checked: state.synced, offset: state.synced_x, action: Event.toggle_switch),
                button.primary(label: "提交", action: Event.submit)
            ]),
            status.badge(label: "在线", tone: 1),
            feedback.modal(open: state.modal_open, backdrop: state.modal_backdrop,
                opacity: state.modal_opacity, offset_y: state.modal_offset,
                title: "确认操作？", detail: "确认后将立即执行。",
                accept_label: "确认", accept: Event.accept, cancel: Event.close_modal, close: Event.close_modal)
        ])))
}
```

### API 约定

- `tone`：`0` 强调色，`1` 成功，`2` 警告，`3` 错误，`4` 中性（`status.badge`）。
- 所有可点击组件接收 `Event` 值；带载荷的事件由应用用枚举构造器传入（TZ 中为
  `nav(0)` 这类裸变体调用，带载荷变体不能只写 `Event.nav`）。
- 无隐藏业务状态：选中值、开关、展开、校验错误、弹层显示、Toast 文案都由 State 持有。
- `forms.field` 始终绘制标签/错误/提示占位，空字符串通过 `hide_empty` 隐藏文本；
  这是为了避开当前 TZ `ui.if` 不能直接比较字符串的限制。
- `forms.slider` 的 `offset` 需要由 State 保存（例如 `state.slider_x`），
  在 Update 中调用 `forms.slider_offset(value: v, steps: 100)` 更新；
  TZ 的 `translate_x` 只接受状态字段或常量。
- 开关动画：`forms.sliding_toggle(label, checked, offset, action)`，offset 由
  `forms.toggle_offset(checked)` 在 Update 中写入（0/20）；`transition_ms: 180`。
- 分段选择动画：`selection.sliding_two` / `selection.sliding_three(offset, ...)`，
  offset 由 `std.controls.segment_offset(index)` 在 Update 中写入（0/56/112 或 0/84）；
  `transition_ms: 190`，复用 tz-controls-preview 的 `segment_track` 结构。
- 页签下划线：`navigation.sliding_tabs(offset, ...)`，offset 由
  `navigation.tabs_offset(index)` 写入（0/84/168）；`transition_ms: 180`。
- 弹层动画：`feedback.modal(open, backdrop, opacity, offset_y, ...)`、
  `feedback.sheet(open, backdrop, offset_y, ...)`、
  `feedback.action_sheet(open, compact, backdrop, opacity, offset_y, ...)`。
  State 保存打开/关闭目标（opacity 0/255、offset 关闭值/0），组件内部只用
  `transition_ms` 与 `transition_easing` 过渡；可点击子项只在 `open` 为真时挂载，
  避免隐藏层挡住下层点击。关闭动画使用胶囊/卡片整体透明度和位移。
- Toast 动画：`feedback.toast` 仍是无状态展示组件；画廊在 `toast_overlay` 外层用
  `opacity: state.toast_opacity` 与 `translate_y: state.toast_y` + `transition_ms: 220`
  实现 0/255 和 -24/0 过渡，关闭按钮同样按 `toast_visible` 条件挂载。

## 与 tz-controls-preview / std.controls 的复用关系

分析了 `bin/tz-controls-preview/controls_preview.tz`（打包后的 std.controls 预览/清单）
和 `internal/lang/stdlib_modules` 中的对应组件，复用路径如下：

| AURAUI 组件 | 复用能力 |
| --- | --- |
| `status.progress` | 直接调用 `controls.progress`（保留填充百分比和 Aura 主题） |
| `status.spinner` | 直接调用 `controls.spinner(frame)`；帧由调用方 State 提供 |
| `status.ring` | 直接调用 `ui_feedback.ring_progress`（12 点离散环） |
| `forms.step` | 直接调用 `controls.step`，避免重复边界判断 |
| `forms.slider_offset` | 复用 `ui_range.offset` 的指针步长映射 |
| `forms.field` | 复用 `controls.field` 的输入/焦点/过渡能力，替换为 Aura 样式 |
| `forms.toggle` / `checkbox` / `radio` | 复用 `ui.button(drag_select:"on/off/choice")` 与 `shape:"check"` 能力 |
| `frames` 悬浮层 | 参考 `ui_orbit_feedback.confirm_layer` 的遮罩 + 背景关闭模式 |
| 画廊多选标签 | 直接调用 `ui_select.selected/remove` 位掩码逻辑 |
| 画廊字段校验 | 直接调用 `ui_feedback.required_error` |
| 所有组件 | 复用 `Styles/Deco/Transition`、圆角、阴影、`backdrop_blur`、`ui.if` 条件槽、事件载荷等标准能力 |

保留的 Aura 自有差异：`ui2.html` 的渐变/多层阴影/字体族/连续动画/拖拽手势无法用当前
TZ Paint 原语表达；这些缺少的底层能力没有用假图层或轮询模拟，统一记录在
[CAPABILITY-GAPS.md](CAPABILITY-GAPS.md)。AURAUI 改用 Aura 纯色令牌、单层阴影、
宿主帧驱动指示器和状态驱动弹层，所有仍可实现的原生交互都保留下来。

## 画廊验证命令

```powershell
.\bin\tz.exe check examples/AURAUI/main.tz --json
.\bin\tz.exe build examples/AURAUI/main.tz --release --target windows-x86_64
.\bin\tz.exe ui-layout examples/AURAUI/main.tz --json > $null
```

已实机截图核对：令牌/按钮/表单/选择/卡片/状态/表格等页面；
测试环境为 Windows 125% 缩放时发现初始窗口宽度按逻辑单位布局、窗口按
物理像素创建导致右侧裁剪，该底层 DPI 问题记录在缺口文档，未在组件内伪造绕行。


## 细节与动画补充（相对 ui2.html）

- 页面背景：`surface.canvas` 叠加 48px `surface.grid()` 网格层（透明度 10，遵守 TZ 布局节点）。
- 卡片：Hero 卡使用底层 GPU 线性渐变原语 `ui.box(gradient_color, gradient_angle)` 还原 ui2.html 的 150° 深蓝→紫对角渐变 + 右上白色高光；进度条同样用渐变原语（90° accent→紫）。
- 品牌渐变：Primary/FAB 用 `ui.button(gradient_color, gradient_angle: 180)` 还原 `.btn--pri` 的浅→深竖向渐变，并与悬停颜色补间共存。Stat/Info Card 按行固定高度对齐，统一 22px 内边距、8px 阴影与行间距；Info Card 图标后 10px、标题后 5px 间距。
- 按钮：所有 `.btn` 统一 14px 圆角（小/大号同 ui2.html）；Primary 系列使用底层 GPU SDF 单层投影；所有交互控件在可用范围内使用 `Styles { Transition { ms: 140–220, easing: "ease_out" } }`，悬停/按下/聚焦的背景、边框与圆角沿交互 motion lane 缓动过渡；Glass/Soft/Danger 的 `hover: Deco` 声明 `shadow_*`，悬停时阴影随过渡缓入、离开时缓出（底层新增 shadow reveal lane）。
- 开关：开启态增加强调色外发光阴影；滑块沿用 `translate_x` + `transition_ms: 180`。
- 输入框：`forms.field(..., label_y)` 用 State 持有标签位置（15 空态 / -10 浮动），`translate_ms: 180` 上浮/下沉；错误态红色描边 + 红色浮动标签。当前焦点不会写入 State，仅在输入值变化时浮动，见缺口文档。
- 加载状态：`status.orbiter(angle)` 为底层 GPU SDF 圆弧原语驱动的平滑旋转圆环（90° 弧段），`status.ring(percent, label)` 为连续任意百分比的真实圆环进度，`status.skeleton_pulse(width, height, radius, x)` 为高光扫过骨架条；画廊用后台 `frame_worker` + `time.sleep` + `ui.state_set` 仅在 Status 页可见时推进帧（无 1ms 轮询、无 UI 线程阻塞）。
- 动效反馈：新增 `aura/motion.tz`，使用原生 `ui.particles` 发射 `action_spark`（跟随最后点击控件）与 `celebrate`；画廊 Primary「发射 →」、Modal 确认、ActionSheet 预约操作会触发粒子。
- 表格：头像、状态 Badge 与行操作完整显示在 490 宽最小表内（当前窗口内容宽度可完整看到全部 6 列）；表头/单元格字符垂直居中并由分隔线划分。
- 侧栏：◆ 图标与品牌左对齐、导航文本垂直居中、激活项不再显示多余箭头。


## 组件 API 一览（antd 风格）

- `button.button(...)` 系列：
  - `primary(label, action)` / `primary_sm` / `primary_lg`
  - `glass(label, action)` / `soft(label, action)` / `soft_sm(label, action)`
  - `ghost(label, action)` / `danger(label, action)` / `disabled(label)`
  - `loading_button(label, action)` / `icon_button(symbol, desc, action)` / `icon_button_sm(...)`
  - `tool_button(symbol, desc, action)`（40x40 顶栏）、`ghost_icon_sm(symbol, desc, action)`（36x36 表格行）
  - `icon_clear(desc, action)`（28x28）、`cancel_block(label, action)`（50px 全宽取消）、`fab(...)`
  - 底层 `ui.button` 新增 `shadow_color / shadow_opacity / shadow_blur / shadow_offset_x / shadow_offset_y`，Primary 组件直接使用原生阴影。
- `input.input(value, placeholder, error, disabled, password, numeric, changed, submit)`
- `input.textarea(value, placeholder, disabled, changed)`
- `input.select(label, error, disabled, action)`
- `input.search(value, placeholder, changed, submit, clear)`
- `input.field(label, value, placeholder, hint, error, has_error, label_y, changed, submit)`
