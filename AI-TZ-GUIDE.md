# 用 TZ 开发新应用：给 AI 的开发指南

这份文档面向要使用 `tz.exe` 从零开发新应用的人或 AI。重点是：**如何组织 TZ 项目、如何写可编译运行的 UI/CLI 程序、如何查 API、如何构建和验收**。不要求了解 TZ 编译器内部实现。

---

## 类型检查与运行时边界

- 同一个结构体的字段、同一函数的参数、同一枚举的变体都不能重名（`TZ1006`）。按值包含自身的结构体和互相按值包含的结构体不合法（`TZ1004`）。未知的 `std.*` 导入即使未使用也会报 `TZ1403`。
- `some`、`ok`、`err` 的值需匹配对应类型参数（`E1002`）。例如 `let o = some(1)` 可推断为 `Option<i64>`，而 `let o: Option<i64> = some("x")` 会在字符串处报错。
- 整数除法和取模的常量零除数报 `TZ1301`。Windows 原生程序遇到动态零除数时向 stderr 写入运算、函数及除数所在行列，退出码 101。静态可识别的直接递归或互递归在栈空间不足时报告函数名，退出码 102。普通 `return 1` 行为不变。CI 可结合 stderr 区分主动返回和运行时故障。
- `i64` 加减乘按 64 位回绕，最大值加一得到最小值。减法需要检测溢出时可用 `math.checked_sub(a, b)` 并匹配 `some` 或 `none`。64 位移位只取计数低 6 位，因此 `1 << 64` 等于 1。显式转换 `u64(-1)` 保留原位模式，等于 18446744073709551615。
- `text.substr(s, start, end)` 取字节区间 [start,end)，端点限制在 0 到字节长度之间，倒置返回空串，不校验 UTF-8 字符边界。对 `"abc"`，区间 (-1,2)、(2,1)、(2,10) 分别得到 `"ab"`、`""`、`"c"`。
- `list.set(xs, i, value)` 越界时返回 `false`，列表保持不变。写入必须成功时可用 `if list.set(xs, i, value) == false { return 1 }`。读取用 `list.get` 区分 `some` 和 `none`。

## 1. 先理解 TZ 应用模型

TZ 是强类型编译型语言，源码后缀 `.tz`，产出独立原生程序（不依赖 Go/Python/Node/LLVM/C Runtime）。

一个典型应用：

```text
State（唯一真值）
  -> Event（控件发出的类型化事件）
  -> Update（纯函数，产生新 State）
  -> View（纯函数，只读 State，返回界面）
  -> 原生 GPU 窗口 / 终端界面
```

核心约束：

- `view` / `update` 必须是 `pure fn`。
- 不要在 `view` 里读文件、发网络、起定时器、改全局变量。
- 业务状态放在 `State`，通过 Event 驱动 Update。
- 不静默降级；优先用编译错误和 `tz check` 定位问题。

---

## 2. 拿到 tz.exe 后第一步

```powershell
# AI 快速语法参考（内嵌在编译器里，最可靠）
.\tz.exe guide

# 查询具体 API 的真实签名
.\tz.exe api ui.box --json
.\tz.exe api text.concat --json
.\tz.exe api --search "gfx2d gradient --json"
```

开发前先查 API，不要从 Rust/Go/JS/HTML/CSS 猜 TZ 语法。

---

## 3. 项目组织

最简单：单文件 `app.tz`。项目变大后：

```text
my_app/
  main.tz              程序入口
  components/
    header.tz          可复用 View 组件
    card.tz
  model/
    state.tz
  assets/
    logo.svg
```

导入：

```tz
import std.ui
import components.header as header
import components.card as card
import model.state as model
```

- 标准库统一 `import std.xxx`，调用写 `xxx.verb(...)`，如 `text.concat`、`list.push`、`ui.rgb`。
- 用户模块可 `as` 别名。
- `main.tz` 是构建入口；构建产物会生成在入口文件旁边。

---

## 4. 最小心智模型：CLI 应用

```tz
import std.io
import std.text

fn main() -> i64 {
    io.print_string("hello from TZ")
    return 0
}
```

构建：`.\tz.exe build hello.tz --release --target windows-x86_64`

---

## 5. 最小 UI 应用模板

```tz
import std.ui

struct State { count: i64 }

enum Event { inc }

pure fn update(state: State, event: Event) -> State {
    match event {
        inc => { return State { count: state.count + 1 } }
    }
}

pure fn view(state: State) -> View {
    return ui.box(width: Size.fill, height: Size.fill,
        background: ui.rgb(15, 18, 26), border_width: 0.0,
        child: ui.column(width: Size.fill, height: Size.fill,
            padding: ui.insets_all(24.0), gap: 12.0, children: [
                ui.text(value: "TZ Counter",
                    style: TextStyle { size: 22.0, weight: FontWeight.bold, color: ui.rgb(244,247,251) }),
                ui.text(value: "count",
                    style: TextStyle { size: 15.0, color: ui.rgb(170,184,202) }),
                ui.button(text: "加一", event: Event.inc,
                    width: Size.fixed(120.0), height: Size.fixed(40.0),
                    style: TextStyle { size: 15.0, color: ui.rgb(255,255,255) })
            ]))
}

fn main() -> i64 {
    ui.app(title: "TZ Counter", width: 360, height: 240,
        initial_state: State { count: 0 },
        update: update, view: view)
    return 0
}
```

构建并运行：

```powershell
.\tz.exe build app.tz --release --target windows-x86_64
.\app.exe
```

UI 关键点：

- `State` 记录要完整声明字段。
- `Event` 用 enum；控件传 `event: Event.xxx`。
- 有载荷事件写 `enum Event { changed(string) }`，Update 中 `match` 解出。
- `ui.app` 的 `initial_state` 建议直接写记录字面量，不要先赋给局部变量再传入。
- `ui.app` 可选 `resizable: true`、`window_mode: WindowMode.custom`、`compact_width`/`wide_width`、`tick_ms` 等，先用 `tz api ui.app --json` 确认版本支持。

---

## 6. 常用 UI 构建块

用 `tz api <name> --json` 查完整参数，常用结构：

- `ui.box`：容器/卡片/背景/圆角/边框/内外边距/裁剪
- `ui.stack`：叠放子节点，配合 `translate_x` / `translate_y` 做定位
- `ui.column` / `ui.row`：线性布局
- `ui.scroll`：可滚动区域，`offset` 绑定 State 滚动值
- `ui.text`：文本，`TextStyle { size, weight, color }`
- `ui.button`：事件按钮，`event:`
- `ui.input` / `ui.textarea`：受控输入，`value` + `event: Event.changed(value)`
- `ui.image`：图片；资源名或 State 中的已解码/运行时图片来源
- `ui.if(condition:, child:)`：条件显示，条件必须是 `bool`
- `ui.for(each:, index:, key:, items:, child:)`：列表渲染
- `Styles` / `Deco`：交互样式（base / hover / pressed / focus）和过渡
- `transition_ms` / `transition_easing` / `transition_kind`：过渡动画

圆角卡片：

```tz
ui.box(width: Size.fixed(320.0), height: Size.fixed(180.0),
    radius: 22.0, background: ui.rgb(12, 15, 22),
    border_width: 0.0, overflow: "hidden", child: content)
```

`overflow: "hidden"` 会裁剪子内容到圆角内。多个视觉图层也可以用同一个圆角或外层裁剪。

---

## 7. 特殊视觉：gfx2d 绘制层

需要渐变光斑、条纹、渐变描边、卡片材质时，使用 `import std.gfx2d`。它可以是 `ui.box` 的 `primitives`，或直接 `gfx2d.layer(...)` / `gfx2d.painted_layer(...)` 放在 `ui.stack` 里，再叠文字。

### 1）直接图元

```tz
let marks = list<gfx2d.Mark>()
list.push(marks, gfx2d.rect(
    a: gfx2d.point(24,24), b: gfx2d.point(368,200),
    color: 789258, alpha: 255, radius: 220, key: 0))
list.push(marks, gfx2d.line(
    a: gfx2d.point(20,20), b: gfx2d.point(200,20),
    color: 16777215, alpha: 200, width: 20))
let data = gfx2d.pack(marks: marks, width: 760, height: 480)
```

View 中使用：

```tz
gfx2d.layer(data: state.data, width: Size.fill, height: Size.fill)
```

### 2）三停靠点渐变 / 渐变描边

```tz
let g = gfx2d.Gradient {
    start: 16711680, mid: 65280, end: 255,
    start_alpha: 255, mid_alpha: 255, end_alpha: 255,
    mid_pos: 128, angle: 90, radius: 22,
    repeat: 0, radial: false, hard: false,
}
let mark = gfx2d.gradient(a: gfx2d.point(24,24), b: gfx2d.point(368,200), paint: g)
```

- `gradient`：3 个 RGB 颜色 + 各自 alpha；`radial: true` 为椭圆径向；`repeat` 做重复；`hard: true` 做硬分界条纹。
- `stroke_gradient`：内侧渐变描边环，`radius`/`width` 用十分之一逻辑像素。

### 3）Paint 描述表（多层材质 + 遮罩）

适合卡片：多个径向光斑 + 暗角 + 条纹遮罩 + rim 边框。

```tz
let paints = list<i64>()
let spec = gfx2d.PaintSpec {
    x0: 74, y0: 64, x1: 145, y1: 115,   // 径向：中心 + 半径；线性：起点 -> 终点
    radius: 220, width: 0, repeat: 0, mask: -1,
    radial: true, hard: false,
    stop0: gfx2d.rgba(6028011, 170),
    stop1: gfx2d.rgba(6028011, 0),
    stop2: 0, stop3: 0,
    pos0: 0, pos1: 255, pos2: 0, pos3: 255,
    count: 2,
}
let ok = gfx2d.push_paint(buffer: paints, paint: spec)
```

```tz
let marks = list<gfx2d.Mark>()
list.push(marks, gfx2d.paint_mark(
    a: gfx2d.point(24,24), b: gfx2d.point(368,200), index: 0, key: 0))
let data = gfx2d.pack(marks: marks, width: 760, height: 480)
```

View：

```tz
gfx2d.painted_layer(data: state.marks, paints: state.paints,
    width: Size.fill, height: Size.fill)
```

Paint 表要点：

- 最多 64 条描述；每条最多 4 个停靠点。
- `mask` 填另一条 Paint 的索引，使用它的 alpha 做遮罩。
- `radius`/`width` 输入使用十分之一逻辑像素。
- **每个 `paint_mark` 的圆角由它自己的描述里的 `radius` 决定**。多层材质如果都要圆角，每层描述都要设相同 `radius`；否则上层方角会溢出底层圆角。
- 完整示例：`examples/ui_paint_cards.tz`。
- 运行时图形效果以 Windows D3D11 为准；Web Canvas 仅近似支持部分 gfx2d 能力。

---

## 8. 图片与资源

打包资源：

```powershell
.\tz.exe build app.tz --release --target windows-x86_64 --asset logo=assets/logo.svg --asset photo=assets/pic.png
```

TZ 中使用资源名：

```tz
ui.image(source: "logo", width: Size.fixed(32.0), height: Size.fixed(32.0), fit: "contain")
```

需要运行时读取本地文件或网络图片时，先查 `tz api ui.image --json`、`tz api image.file`、`tz api image.url` 等当前源码文档；不要把不存在的构造函数写进代码。

---

## 9. 列表、输入和事件

```tz
enum Event { changed(string), send }

pure fn update(state: State, event: Event) -> State {
    match event {
        changed(v) => { return State { ..state, draft: v } }
        send => {
            if text.len(state.draft) == 0 { return state }
            let next = list<string>()
            for m in state.messages {
                if list.push(next, m) == false { return state }
            }
            if list.push(next, state.draft) == false { return state }
            return State { ..state, messages: next, draft: "" }
        }
    }
}
```

- `State { ..state, field: value }` 创建修改后的副本。
- 不要在 pure Update 中原地修改 `state.messages`；先建新列表再替换。
- 输入控件是受控的：`value: state.draft, event: Event.changed`。
- 列表渲染用 `ui.for`；每项要有稳定 `key`（例如索引或业务 ID）。

---

## 10. 构建、调试、验收流程

```powershell
# 1. 查语法/API
.\tz.exe guide
.\tz.exe api ui.box --json

# 2. 类型检查
.\tz.exe check app.tz --json

# 3. 正式构建
.\tz.exe build app.tz --release --target windows-x86_64

# 4. 运行测试窗口
.\app.exe
```

常见检查：

- 编译报错先看错误码、文件、行列；UI/native 错误常以 `TZ2802` 开头。
- 视觉问题用真实窗口截图/像素验收，不要只看“编译成功”。
- 动画/交互问题优先检查 `State -> Event -> Update -> View` 是否真的闭环，以及是否误用静态索引/静态样式。
- 若修改源码结构或构建配置，注意产物是否还在源码旁；构建前可把入口复制到临时目录，避免把 `.exe` 混进源码目录。

---

## 11. TZ 语法避坑清单

来自真实编译器的常见坑：

1. **没有分号**。
2. **没有 `else if`**；写 `else { if ... }`。
3. **不支持十六进制字面量**：用十进制，如 `16777215` 表示白色。
4. **调用 3 个及以上参数的函数必须用命名参数**：
   ```tz
   fn rgb(r: i64, g: i64, b: i64) -> i64 { ... }
   let c = rgb(r: 92, g: 214, b: 235)
   ```
5. **大结构体实参先赋给局部变量**再传给函数，不要把函数返回值直接作为大结构体参数。
6. **没有 `+=` / `++` / `--`**；写 `i = i + 1`。
7. **没有 truthy/falsy**；条件必须是 `bool`。
8. **`let` 不可变，`var` 可变**；`pure fn` 不能 IO/分配/原地改借入集合。
9. **`ui.app` 的 `initial_state` 直接写记录字面量**，不要传局部变量。
10. **颜色**：UI 用 `ui.rgb(r,g,b)` / `ui.rgba(r,g,b,a)`；gfx2d 颜色是十进制 `0xRRGGBB` 等价整数。
11. **不要用 HTML/CSS/JS 思路**：TZ UI 是自绘声明式 View，不是 DOM；样式是类型化字段/记录。
12. **先查 `tz api`**，不要凭 Rust/Go/TS 记忆写标准库函数名。
13. 字符串是 UTF-8 字节串；二进制用 `Bytes`，不要在 `string` 上做可变缓冲操作。
14. 网络/文件/资源失败要有明确判断和返回；不要吞掉错误返回 0。

---

## 12. 推荐示例

- 静态卡片材质：`examples/ui_paint_cards.tz`
- 聊天 UI + 动画 + 输入：`examples/ui_tavern.tz`
- 粒子效果：`examples/ui_particles.tz`
- 自定义窗口/分栏工作台：`examples/tzcli/pi-workbench.tz`
- 组件库：`examples/ui_foundation/gallery.tz`
- 音频/视频播放器：`examples/ui_audio_player.tz`、`examples/ui_video_player.tz`

---

## 13. AI 输出约定（建议）

AI 生成 TZ 应用代码时，按以下顺序：

1. 先用 `tz guide` / `tz api` 核对关键 API。
2. 先给可运行的 State/Event/Update/View 骨架。
3. 再按模块添加业务、UI、gfx2d 材质或资源。
4. 主动运行 `tz check`；能运行时运行 `tz build` 和真实窗口验收。
5. 遇到语法/ABI/诊断错误不要绕过，报告错误码并修复调用方式或代码结构。

---

## 14. Web/HTML 导出

`--target web` 可以把符合 Web 子集的 TZ UI 应用导出为 `app.mjs` + `app.html`（HTML 可离线打开）：

```powershell
.\tz.exe build app.tz --release --target web
```

Web 子集目前只支持简单的 `State` 字段、单个 View 返回树、基础 `ui.row/column/stack/text/button/input/box`、`gfx2d.layer` 的常用图元，以及资源图标/图片子集。`PaintSpec` 描述表、`painted_layer`、完整玻璃/粒子/复杂动画和全部 `std.controls` 尚未完全支持。`release/web/paint-cards/` 提供一个 Web 兼容的卡片示例源码与导出结果。
