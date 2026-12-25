# TZ：让 AI 直接写出原生程序的语言

TZ（TZero）是一门面向 AI 编程的强类型语言，源文件后缀是 `.tz`。

它想解决的问题很直接：**让 AI 生成的应用不是一堆脚本或网页，而是可以直接运行的独立原生程序。**

TZ 编译器本身用 Go 编写，但生成出来的程序不依赖 Go、Python、Node.js、LLVM 或浏览器。你拿到 `tz.exe` 和一份 `.tz` 源码，就能在 Windows x64 上编译出独立 `.exe`。

---

## 为什么要再造一门语言？

现在 AI 写代码通常有几个痛点：

1. **看得懂，但跑不起来**：依赖装不全、版本不一致、运行环境缺失。
2. **动态语言错误发现太晚**：拼错字段、类型不对，运行时才炸。
3. **写界面绕一大圈**：写 HTML/CSS/JS，再套 Electron 或浏览器；一个桌面工具最终变成一整套网页工程。
4. **AI 修改后行为不稳定**：状态散落在各处，交互靠隐式事件和副作用，改一处坏一处。

TZ 的选择是：

- **强类型 + 静态检查**：很多错误在编译时直接报错并给位置。
- **单一状态模型**：State 是唯一真值，Update 是纯函数，View 只读 State。
- **自绘原生 UI**：不依赖 HTML/CSS/WebView，直接生成 D3D11 原生窗口。
- **显式错误，不静默降级**：能力不支持、参数不对、运行时失败都明确报出来。
- **产物简单**：一个 `.tz` 入口，编译成一个 `.exe`。

---

## 能做什么？

### 命令行工具

读写文件、处理文本/JSON、网络和标准库调用。适合写小工具、转换器、自动化脚本的原生版本。

### 原生桌面 UI

TZ 自带 `std.ui`，用声明式 View 描述界面：

- 布局：`ui.box`、`ui.column`、`ui.row`、`ui.stack`、`ui.scroll`
- 控件：按钮、输入框、文本、图片、列表、条件显示
- 样式：圆角、背景、边框、阴影、主题色、悬停/焦点/按下状态
- 动画：状态驱动的过渡、滚动入场、弹簧效果

界面直接由 GPU（Windows 上 D3D11）绘制，不启动浏览器。

### 复杂二维视觉效果

通过 `std.gfx2d` 可以做：

- 多色径向光斑、线性渐变、三停靠点渐变
- 带 alpha 遮罩的纹理/条纹
- 渐变描边（rim / 高光边框）
- 粒子、圆角裁剪、叠加合成

仓库里的 `examples/ui_paint_cards.tz` 就演示了车载控制卡片面板那一类效果：深色圆角卡片、顶部暖光、青紫环境光、条纹露营模式、渐变描边和底部胶囊按钮。

### 更大的应用

仓库里已有聊天工作台、组件画廊、音乐/视频播放器、粒子实验、玻璃材质实验等示例。它们不是网页套壳，而是 TZ 自己编译出来的原生窗口程序。

---

## 一个最小的 TZ 程序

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
                ui.button(text: "加一", event: Event.inc,
                    width: Size.fixed(120.0), height: Size.fixed(40.0),
                    style: TextStyle { size: 15.0, color: ui.rgb(255,255,255) })
            ]))
}

fn main() -> i64 {
    ui.app(title: "TZ Counter", width: 360, height: 240,
        initial_state: State { count: 0 }, update: update, view: view)
    return 0
}
```

编译：

```powershell
.\tz.exe build app.tz --release --target windows-x86_64
```

生成 `app.exe`，双击即可运行。

---

## TZ 适合谁？

- 想用 AI 快速做**原生小工具、桌面面板、控制台应用**的人；
- 不想为一个小界面背 Electron、Node、浏览器和构建链的人；
- 希望 AI 生成代码后能有明确静态检查、能稳定迭代的人；
- 想学习“强类型 + 状态驱动 + 原生自绘 UI”这套思路的人。

目前 Windows x86-64 是主要执行验证目标；Linux 相关后端仍在按能力完善。它不是要替代所有语言，也不是面向 Web 页面的框架。它专注做一件事：**让 AI 写出的应用，编译出来就是独立程序。**

---

## 怎么开始？

1. 下载 `tz.exe`，先运行 `tz.exe guide` 看语法速查。
2. 写一个 `hello.tz` 或最小 UI 例子。
3. 用 `tz.exe check app.tz --json` 检查代码。
4. 用 `tz.exe build app.tz --release --target windows-x86_64` 编译。
5. 运行生成的 `.exe`。

AI 开发助手可以先阅读配套文档 [AI-TZ-GUIDE.md](AI-TZ-GUIDE.md)。更完整的语言与能力说明可在源码仓库的 `docs/` 目录查看。
