# Mechanical Walker Plugin (`mechanical_spider.tz`)

TZ 原生实现的机械蜘蛛效果插件，对应 `fix_syntaxerror_in_mechanicalwalker_update.html`：

- 8 条等长三段 IK 腿（`L1 = L2 = L3 = 54`），交替三足步态
- 文字锚点粘附、落脚闪光、丝线拖尾
- 行为状态机：`IDLE / CRAWL / DASH / POUNCE / CHASE`
- 点击吸引、Follow 跟随、Wander 漫游
- Debug 显示锚点与 IK 目标虚线（420ms 文字高亮）
- 三套主题（Cyan / Emerald / Amber）
- 原生玻璃 HUD：模式、丝线、Debug、速度滑块（0.4x–2.2x）、主题选择

绘制使用 `std.gfx2d` 的图元、变换、虚线和径向柔光，逆运动学使用 `std.math`。纯展示层使用 `gfx2d.layer`，交互层由宿主绑定按钮事件。插件保留步态、主题和行为状态。

## 文件

- `mechanical_spider.tz`：可作为单文件导入的插件（复制到宿主 `main.tz` 同目录）
- `demo.tz`：完整页面复刻 demo（导入插件）
- 底层缺口记录：`../../docs/next/TZ-plugin-lowlevel-capabilities.md`

## 接入方式

把 `mechanical_spider.tz` 放到宿主入口同目录，然后：

```tz
import std.ui
import mechanical_spider as spider

struct State {
    // ...宿主字段
    spider: List<f64>,     // Walker 状态句柄（插件内部布局）
    prims: List<i64>,      // 渲染命令流
    speed: i64,            // 速度档位 0..18（0.4x..2.2x）
    speed_x: i64,          // 速度滑块 thumb 偏移
    running: i64           // 非零时启用窗口定时器
}

enum Event {
    // ...宿主事件
    frame_tick(i64), pointer(i64), attract,
    wander, follow, silk, debug, speed(i64), theme(i64)
}
```

### update

```tz
frame_tick(elapsed) => {
    var dt_ms = elapsed
    if dt_ms < 1 { dt_ms = 1 }
    if dt_ms > 50 { dt_ms = 50 }
    let w = spider.step(walker: state.spider, dt: f64(dt_ms) / 1000.0)
    let p = spider.render(walker: w)
    return State { ..state, spider: w, prims: p }
}
pointer(p) => {
    return State { ..state, spider: spider.on_move(w: state.spider, packed: p) }
}
attract => {
    return State { ..state, spider: spider.click(w: state.spider) }
}
wander => {
    return State { ..state, spider: spider.set_mode(w: state.spider, mode: 0) }
}
follow => {
    return State { ..state, spider: spider.set_mode(w: state.spider, mode: 1) }
}
silk => {
    return State { ..state, spider: spider.toggle_silk(w: state.spider) }
}
debug => {
    return State { ..state, spider: spider.toggle_debug(w: state.spider) }
}
speed(level) => {
    let lv = spider.clamp_speed(level: level)
    let w = spider.set_speed_level(w: state.spider, level: lv)
    return State { ..state, spider: w, speed: lv, speed_x: spider.speed_offset(level: lv) }
}
theme(t) => {
    return State { ..state, spider: spider.set_theme(w: state.spider, theme: t) }
}
```

### view

把覆盖层放在宿主内容之后、HUD 之前（HUD 位于覆盖层上方，按钮可点击）：

```tz
spider.overlay(prims: state.prims, click: Event.attract, move: Event.pointer)
spider.hud_layer(
    w: state.spider, speed: state.speed, speed_x: state.speed_x,
    wander: Event.wander, follow: Event.follow,
    silk_event: Event.silk, debug_event: Event.debug,
    speed_event: speed(state.speed),
    theme_cyan: theme(0), theme_emerald: theme(1), theme_amber: theme(2))
```

如果只需要展示、不需要点击/跟随交互，可用 `spider.passive(prims: state.prims)`。

### 初始状态与锚点

```tz
let anchors = list<i64>()
// 方式 1：默认网格（传空列表也会自动生成）
// 方式 2：从文本块采样近似锚点
spider.add_text_block(out: anchors, left: 152, top: 81, right: 840, bottom: 157, step_x: 70, step_y: 38)
// 方式 3：手动点
list.push(anchors, spider.point(x: 237, y: 696))

let w = spider.init(width: 1200, height: 820, anchors: anchors)
let p = spider.render(walker: w)

// main 中初始化 w 和 p 后启动窗口
    ui.app(title: "Mechanical Walker", width: 1200, height: 820,
        initial_state: State { ..., spider: w, prims: p, speed: 6, speed_x: spider.speed_offset(level: 6),
            running: 1 },
        update: update, view: view, tick_ms: 16, tick_field: "running", on_tick: Event.frame_tick)
```

## 公共 API 摘要

状态：`init(width, height, anchors) -> List<f64>`、`step(walker, dt)`、`render(walker)`、
`on_move(w, packed)`、`click(w)`、`click_at(w, x, y)`、`set_mode(w, mode)`、
`toggle_silk(w)`、`toggle_debug(w)`、`set_theme(w, t)`、`set_speed_level(w, level)`、
`clamp_speed(level)`、`speed_offset(level)`、`speed_text(level)`、`behavior_text(w)`、
`theme_of(w)`、`mode_of(w)`、`silk_on(w)`、`debug_on(w)`、`set_anchors(w, anchors)`、`resize(w, width, height)`。

视图/辅助：`overlay(prims, click, move)`、`passive(prims)`、`hud(...)`、`hud_layer(...)`、
`default_anchors(width, height)`、`add_text_block(...)`、`point(x, y)`。

## 限制

- 插件使用现有 `ui.button(primitives)` 命令流；全屏覆盖层会接收指针事件，所以 HUD 必须放在覆盖层之后。
- `prims` 坐标是运行时逻辑像素，锚点与 `width/height` 需匹配宿主当前布局尺寸；窗口缩放后调用 `resize`/重建锚点。
- 文字锚点目前由宿主提供/近似网格生成，尚未自动读取宿主文字词框（见底层缺口文档）。
- 用窗口定时事件接收实际经过的毫秒数，按 dt 推进。16 ms 是请求间隔，实际帧率受窗口消息和呈现节奏影响。单步最多推进 50 ms，避免长时间阻塞后跳跃。

## 构建

```powershell
.\bin\tz.exe check examples/SPIDERUI/demo.tz --json
.\bin\tz.exe build examples/SPIDERUI/demo.tz --release --target windows-x86_64
```
