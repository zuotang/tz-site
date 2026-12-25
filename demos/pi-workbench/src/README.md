# tzcli — TZ 编码智能体 CLI（pi 形状）

一个自包含的原生 TZ 工程目录（不依赖 Go Runtime）。模型提议工具调用 → CLI 执行 M2 工具 → 结果写回会话 → 下一轮，直到模型不再调用工具或到达轮次上限。

## 目录（工程结构）

```
examples/tzcli/
  main.tz           控制台 CLI 入口（std.console 行式交互）
  ui.tz             std.ui 前端入口：同一份 State/Update/View 直接导出 TUI 与 GPU UI
  events.tz         共享 UI 事件枚举（changed / send）
  components/       可复用 UI 组件（纯函数返回 View，无业务状态）
    header.tz        标题 + 状态栏
    transcript.tz    可滚动对话面板（有界圆角容器）
    composer.tz      输入框 + 发送按钮行
  config.tz         key=value 配置读取、相对路径解析、配置目录解析
  prompt.tz         系统提示 + 有界项目上下文（system_file，默认 AGENTS.md）
  transcript.tz     控制台会话消息序列化、JSONL（自动建目录）、resume 回放
  turn.tz           控制台单轮流式对话（spawn 请求 + 有界 SSE 抽取）
  tools.tz          工具 schema（UI 安全：read/write/edit/search/skill）与进程内派发
  skills.tz         Pi 式技能发现/登记/按需加载（非阻塞 fs，console 与 UI 通用）
  tools/
    read.tz write.tz edit.tz search.tz   UI 安全工具模块（非阻塞 fs 调用）
    bash.tz          仅控制台：显式 argv 启动子程序（pipe 为阻塞调用）
    shell.tz         控制台工具层：bash + tools.dispatch 组合，只被 main.tz 引入
  config.example.txt
  skills/code-review/SKILL.md  示例技能（开箱可用）
  scripts/build.ps1    构建控制台 CLI
  scripts/build-ui.ps1 从同一 ui.tz 导出 TUI 与 GPU UI 两个产物
  scripts/run.ps1      按配置运行控制台 CLI
  scripts/test.ps1     原生自检（models/skills，不依赖网络）+ Go 回归（本地 TLS mock）
```

工具全部是 `tools/` 下的 TZ 模块（嵌套导入 `import tools.read` 等），由 CLI 进程内直接调用，不需要单独的工具 exe。

## UI（TUI 与 GPU UI 同源导出）

`ui.tz` 就是 pi 式的应用界面层：State 是唯一真值，`update` 纯函数，`view` 只读 State 并组合 `components/*`；同一份源码可导出两种前端：

```powershell
# TUI（终端后端）
bin	z.exe build examples/tzcli/ui.tz --release --target windows-x86_64 --ui=terminal
# GPU UI（Win32 + D3D11）
bin	z.exe build examples/tzcli/ui.tz --release --target windows-x86_64 --gpu
# 或一次构建两个产物（ui-tui.exe / ui.exe）
pwsh -File examples/tzcli/scripts/build-ui.ps1
```

- **组件化**：`components/header.tz`、`transcript.tz`、`composer.tz` 都是 `pub pure fn -> View`，只依赖入参与 `std.ui`（composer 通过共享 `events.Event` 发 typed event），不含业务状态、不直接访问配置/网络，可在其它 TZ UI 中直接复用。
- **引擎协程**：模型请求与 UI 安全工具（read/write/edit/search）在同一个后台协程里运行，结果经 `ui.state_set` 发布；HTTP 与工具都是非阻塞/有界调用。
- **bash 边界**：`bash` 的 pipe 读取是阻塞调用，导入 `std.process` 还会把 `ntdll.dll` 带进导入表（GPU UI 导出会超出导入描述符表预算），因此 `tools.bash` 只由控制台的 `tools/shell.tz` 引入，UI 的工具 schema 只注册 read/write/edit/search。
- **范围说明**：UI 前端目前使用内存会话（不做 JSONL 落盘与 resume）；console CLI 保留完整会话日志/压缩/resume/交互模式。

## Pi 工作台的模型设置

在 `pi-workbench.tz` 的「设置 → 模型请求」选择本机或 HTTPS。

如需让外部 AI 帮忙填本机模型，先在右侧开启 MCP 服务（默认关闭，自动保存），再点击「允许 MCP 填写一次本机模型」，向已连接工作台 MCP 服务的 AI 提供窗口编号、模型 ID 和端口。两分钟内有效，可取消。收到后先核对表单，再自行保存或还原。[配置步骤与调用示例](../../docs/mcp.md)

保存后，输入栏的 🤔 菜单跟随当前连接。官方 api.deepseek.com 的 deepseek- 系列可选关闭、低、高（默认）、最高。思考内容和回答分开显示，可展开或折叠。本机模型保留原有六档，两套选择在本次运行内独立保留。其他 HTTPS 服务不附加 DeepSeek 参数。

- 本机使用 127.0.0.1，默认端口 18775。填写服务端实际支持的模型 ID 和端口，可选填单行系统提示词。
- 选择 DeepSeek 会填入 api.deepseek.com、443 和 deepseek-flash。其他兼容服务选择 HTTPS，填写主机名、端口和模型 ID。公开服务使用标准库内置根证书。直接输入或粘贴 API 密钥，点击「保存并应用」。已保存的密钥默认折叠，点击「查看并编辑」可修改，清空后保存即可移除。切换服务、修改主机名或端口会清空密钥草稿。原配置中的密钥只在原 HTTPS 主机和端口一致时沿用。
- 「测试连接并获取模型列表」请求已保存地址的 /models（本机为 /v1/models），不提交会话。最多显示 12 个模型 ID。
- 「保存并应用」把设置写入配置路径加 `.workbench` 后缀的文件，下一次发送使用新设置。该文件以明文保存系统提示词和 HTTPS 密钥，请勿分享或提交。原配置文件保持不变。「还原」撤销尚未保存的表单修改。
- 改变服务后已有会话仍保留。需要隔离历史时先新建会话。本机模式可在「上下文」预约压缩。Android 尚未验证联网请求。

## 配置

见 `config.example.txt`。关键项：

| 键 | 含义 |
|---|---|
| `api_key` `host` `model` `route` `port` | openai 会话；`route=1` 直连 `127.0.0.1:port`（mock），`route=3` 系统解析器 |
| `root` | 可选的自定义 TLS 信任锚（单条 DER，相对配置文件目录解析）。省略时用标准库内置公共 CA——公开 HTTPS（`route=3`）无需填写；`route=1` 的自签名 mock 必须提供 `root=` 才会被信任。`root=` 指向的文件读不到时报 `tzcli: config: invalid root=` 并返回退出码 2。 |
| `session` | 会话 JSONL（每行一条消息）；`resume=1` 时启动先回放 |
| `system` `system_file` `context_max` | 系统提示词与项目上下文（截到行边界、总长 ≤1023，受 openai system 槽限制） |
| `interactive` | 1 = 交互模式：每行 stdin 一个任务，共享同一会话；`exit`/`quit` 或 EOF 结束 |
| `max_turns` `tool_timeout_ms` `tool_cap` | 轮次上限、工具墙钟超时、工具输出字节上限 |
| `task` / `task_file` | 本次任务文本 |
| `skills_dir` `skills_advertise` | Pi 式技能根目录（相对配置目录，默认 `./skills`）；`skills_advertise` 为 1 KiB system 槽里给技能列表预留的字节上限（默认 320） |

## 运行边界

- **模型只提议工具**：任何模型文本都不会被当命令执行；工具按显式 argv 启动（无 shell、不重新分词），捕获 stdout+stderr，带字节上限与超时。
- **流式轮次**：`chat_stream_begin` → `spawn(request)` → `join` → 有界 `chat_stream_step_budget` 抽取。main 不能 yield，所以必须 `join`（不能 spawn 后忙等）；`chat_stream_begin` 会清空上一轮累积的 tool calls。
- **会话归 CLI**：每条消息（user / assistant / assistant.tool_calls / tool result）序列化一次，写进 openai 会话与 JSONL 的字节完全一致；`resume=1` 逐行 `append_raw` 回放。
- **压缩**：历史槽 131072 字节；溢出时 `history_compact` 丢弃最旧整轮并**在原位置留一条 `{"role":"user","content":"[compacted: earlier turns omitted]"}` 摘要通知**，**保留首条任务消息（pinned）**，只在下一条是 user 轮的边界切分（不拆散 assistant.tool_calls 与 tool 结果）；无更早轮可切时兜底连同 pinned 一起丢弃（通知成为首条消息）；`history_dropped(h)` 触发时循环打印 `[compacted] oldest turns dropped from history`。
- **工具**：`read`/`write`/`edit`/`search`/`bash` 都是 `tools/` 下的进程内 TZ 模块；`read` 按行编号、`write` 支持 create/overwrite/append、`edit` 精确替换（多处匹配默认冲突）、`search` 按 glob 名称或内容子串有界遍历、`bash` 用显式 argv 启动子程序（无 shell）并有 `tool_cap` 与 `tool_timeout_ms` 上限。未知工具/坏参数变成一条 tool 结果字符串，不崩溃。

## 技能（Skills，Pi 式）

除工具外，tzcli 支持 Pi 风格的**技能**：可复用的指令包，只在相关时按需加载，避免把全文提前塞进上下文。

- **格式**：`<skills_dir>/<name>/SKILL.md`（`skills_dir` 默认 `./skills`，相对配置目录解析）。文件开头用 `---` frontmatter 声明 `name:` 与 `description:`，闭合 `---` 之后是完整指令正文；同目录其他文件为捆绑资源。
- **登记（廉价）**：`prompt.build_system` 扫描目录，把每个技能的 `- name: description` 追加到 system 提示（受 `skills_advertise` 字节预算与 1 KiB system 槽限制），**不含正文**。
- **加载（按需）**：新增 `skill` 工具（在 `tools.schema`/`tools.dispatch`），`skill({"name": "..."})` 返回该技能正文 + 捆绑文件清单。模型判断相关才调用。未知名 `ERROR NOT_FOUND`，缺 `name` `ERROR BAD_INPUT`。
- **无阻塞 / 无审批**：`skills.tz` 只用非阻塞 `fs.read_bytes`/`list_dir`/`exists`，UI 安全；console 与 workbench 都接入 `skill` 工具，加载不需要用户审批。技能正文里可引导模型用已有的 `read`/`bash`（bash 仅 console）处理捆绑脚本，不新建执行通道。
- **示例**：`skills/code-review/SKILL.md` 开箱可用；默认配置下会被登记并可被 `skill({"name":"code-review"})` 加载。

## 使用

```powershell
pwsh -File examples/tzcli/scripts/build.ps1
Copy-Item examples/tzcli/config.example.txt examples/tzcli/cfg.txt
# 填入 api_key
pwsh -File examples/tzcli/scripts/run.ps1 -Config examples/tzcli/cfg.txt
pwsh -File examples/tzcli/scripts/test.ps1
```

回归（`internal/compiler/agent_loop_windows_test.go`）：
- 真实工具链：`write out.txt` → `read out.txt` → 模型收尾；断言请求带 `tools` + 系统提示 + 项目上下文（`system_file=NOTES.md` 的 `PROJECT-CONTEXT-TZCLI`）；
- 会话 `sessions/run.jsonl` 每行是消息对象；`resume=1` 二次启动请求回放了日志（`tool_calls`/`WRITE_OK`/`all done`）；
- `openai_compaction_windows_test.go`：长会话触发压缩、钉住首条任务消息、丢弃中段旧轮、压缩后历史仍以 user 轮开头。

## 测试覆盖

| 用例 | 覆盖 |
|---|---|
| `TestNativeAgentLoopRunsTool` | 进程内 `write` → `read` → 模型收尾；请求带 `tools` + 系统提示 + `system_file` 项目上下文；会话 JSONL；`resume=1` 回放 |
| `TestNativeAgentLoopEditBashSearch` | 进程内 `edit` / `bash`（显式 argv 跑 `hostname.exe`）/ `search`；写盘结果落验 |
| `TestNativeTZCLIInteractive` | `interactive=1`：两行任务共享会话、`tzcli> ` 提示、`quit` 退出、会话日志记录两个任务 |
| `TestNativeOpenAIHistoryCompaction` | 80 轮触发压缩、钉住首条任务、丢弃中段旧轮、保留最新轮与摘要通知、128 KB 预算 |
| `examples/m2/run_read.ps1` | `read_file` 恢复 64 KiB 读块后 TP-022 全套 69 项 PASSED（此前 64 KiB 误报随 GC 缓冲误释放修复后不再复现） |

| `TestNativeTZCLIStartupAndConfigDir` | 无配置时给出 `tzcli:` 诊断并非静默退出；`--help`；配置里的相对路径按配置文件目录解析 |
| `TestNativeTZCLIUIExportsBothBackends` | 同一个 `ui.tz` 成功导出 TUI（terminal backend，无 d3d11）与 GPU UI（含 d3d11.dll）两个原生产物 |
| `examples/tzcli/models_selftest.tz` | 不依赖网络/密钥的**原生自检**：`bin/tz.exe build` 生成真实 PE，覆盖 `workbench_models` 的 read/validate/encode/settings/valid_key/key_for/is_deepseek/effort/load 共 29 项断言（本机与远程模型设置面板的纯逻辑）；退出码即失败项数。已接入 `scripts/test.ps1` 首段（`workbench_models self-check`） |
| `examples/tzcli/skills_selftest.tz` | 不依赖网络的**原生自检**：自建临时技能目录，验证 `skills` 模块的发现/登记/按需加载/名称回退/错误路径（共 12 项）并自动清理；退出码即失败项数。已接入 `scripts/test.ps1`（`skills self-check`） |
运行：`pwsh -File examples/tzcli/scripts/test.ps1`。UI 双导出也在其中（`TestNativeTZCLIUIExportsBothBackends`）。

## 当前原生 UI 验收

- 视觉参考：`design/claude-index.html`。这是 TZ 原生工作台，不依赖浏览器。GPU 版使用自绘标题栏：顶部可拖动，边角可缩放，右上有最小化、最大化/还原和关闭。
- 当前是离线模拟：输入框支持多行：Enter 换行，Ctrl+Enter 或点击发送提交；也可以停止正在进行的模拟。不会连接模型或执行真实工具。
- UI 保留开场示例并显示最近两轮；完整文本只存在于本次进程内存中，未接入长期保存或历史翻页。
- GPU 用真实窗口验证自绘窗口动作、多行换行、点击发送、回复、停止和初始内容保留。注意：GPU 编辑器偶尔未清除已发送的草稿，下一次输入前可用 Ctrl+A 替换旧文字；自动验收明确不把自动清空当成已通过。
- 从仓库根目录运行 `python examples/tzcli/tests/ui_smoke_windows.py`（Windows、Go、Python 3）。测试走正式 CLI 构建和独立 GPU 像素读取，所有临时产物都在临时目录，不执行真实工具。
- 本次若旧程序仍在运行，打开并行版 `.\examples\tzcli\ui-custom.exe`；常规构建输出仍为 `.\examples\tzcli\ui.exe`。终端版也已编译，交互验收覆盖的是 Windows GPU 版。

## 已知限制

- 交互模式是基于 stdin 行的普通提示循环（`console.read_line`），没有全屏编辑/历史回滚；每次任务仍受 `max_turns`、工具超时与字节上限约束。
- 压缩只丢最旧整轮并留固定通知，不做模型生成的摘要；`system` 提示在独立 1 KiB 槽，不参与压缩。
- `bash` 工具启动的子程序路径受 Windows `spawn_attached` 命令行重分词边界限制（含空格路径需 8.3 短路径或相对路径）。
- 配置/启动失败现在都会打印 `tzcli: ...` 并返回明确退出码；`--help` 列出用法。


## 白色 Pi 工作台（Windows 原生 GPU）

`pi-workbench.tz` 是原生入口，`design/pi-workbench.html` 只是视觉参考。

```powershell
bin\tz.exe build examples/tzcli/pi-workbench.tz --release --target windows-x86_64 --gpu
examples\tzcli\pi-workbench-qwen4.exe examples\tzcli\qwen4.local.example.txt
```

- 本地配置只连接 `127.0.0.1:18775/v1/chat/completions`。先由用户启动 `K:\ai\llama\start-qwen4.ps1`；工作台不会启动、重启或改动模型进程。没有配置文件时，工作台也默认尝试本机 Qwen4。既有远程配置仍走 HTTPS 与原 DER 信任锚。
- 实时流式增量写入同一个回复气泡。停止本地请求会断开客户端连接；当前未完成的回合不会混入后续上下文。
- 点「+ 附件」可选一个 UTF-8 文本（8 KiB）或 PNG/JPEG（512 KiB），发送前可以移除。选中文件只在本地读取；点发送才传文字或图片数据，不发送本地路径。图片只给本机 Qwen4，且只在当前轮送入模型；远程配置不会转发图片。需以视觉模式启动 llama-server。
- 上下文压缩复用 Pi 的做法：在完整回合边界划分较早与近期记录，用同一个模型摘要较早轮次；后续复用摘要和近期原文，原始会话气泡不删除。当前按 UTF-8 字节预算触发，不显示虚构的 token 数。也可在「上下文」面板安排下次发送时压缩。摘要失败不静默丢历史。
- 配置 `agent_tools=1` 后，工作台支持模型请求读取一个本地文本文件。它先在对话中显示路径，只有点「允许一次」才读取并交给本机模型。拒绝或停止不会读文件；工作台不执行 shell，也不写文件。读取工具最多连续执行 4 轮。
- 原生窗口的会话、分支和摘要仍保存在当前进程内。已有控制台 Agent（`main.tz`）可使用同一 `provider=qwen4_local` 配置，继续提供 JSONL 保存/恢复及 read、write、edit、search、bash，每次本地模型发起的工具操作都要求在控制台输入 `yes`。工作台没有挂接控制台的会话日志、写入/执行能力，也未接入 Pi 的扩展接口。

### 可复用单选组件（独立试样）

`components/radio.tz` 是一个纯函数、可换皮的单选组件：页面的 `State` 只存一个选中索引，`update` 用 `choose` 检查范围；`option` 接收选中索引、调用方的 `Event` 和 `Styles`，不额外存一份选中标记。把模块放进另一个 TZ 项目的 `components/`，即可用那个项目自己声明的 `Event`。当前复用 TZ 按钮的焦点和激活行为，不承诺方向键组内导航或原生无障碍单选组语义。

> 注：工作台右栏已改为「模型请求 / 上下文」两页设置面板（见上文「Pi 工作台的模型设置」），不再使用 `components/radio.tz`；该模块仅作为可复用试样保留，仓库内没有构建它的入口或 `pi-workbench-radio*.exe`。

### Pi 工作台中的 ChatGPT 浏览器（原生 TZ，全自动）

`pi-workbench.tz` 右侧设置栏的「浏览器」页现在由 TZ 原生直连 Browser MCP，不需要额外桥接脚本、令牌文件或端口配置：

- 主程序自动查找本机 Node 和已安装的 Browser MCP（`@browsermcp/mcp`），无需填写任何路径或配置。
- 点击「切换到 ChatGPT 对话」后，输入框消息直接通过 Browser MCP 发送给 `chatgpt.com`；回复以 `WEB` 气泡显示并附带会话链接。
- 每个工作台会话自动绑定一个独立的内部会话 ID（首次发送时生成），新建会话会绑定新对话，切回旧会话继续原对话；用户不需要看到或填写 ID。
- 浏览器对话不发送附件、不自动上传项目文件；发送失败或回复不完整时不会自动重发。
- 右侧「浏览器」页只显示自动连接状态、当前会话 ID 和会话链接，不暴露内部路径或认证细节。

### 大模型指导本地 Qwen（原生 TZCLI）

把任务保存为 `task.json`：`{"goal":"汇总库存","acceptance":["按名称排序","只输出结果"]}`。
把大模型的建议审核后保存为 `plan.json`：`{"steps":["合并同名项","排序并格式化"]}`。

```powershell
.\bin\tzcli-coach.exe coach .\task.json .\plan.json .\expected.txt
```

`expected.txt` 可省略。它只用于本地精确比对（忽略首尾空白），不进入模型请求；省略时输出 `unverified`。入口完全由 TZ 实现，复用本地模型流式接口，固定连接 `127.0.0.1:18775`。只输出结果，不执行命令、不修改文件。手动方案只执行一轮。

可手动导入方案，也可通过下面的原生 MCP 入口取计划。主程序 Pi 工作台也提供浏览器/导师 GUI 入口。

Windows 测试：`examples/tzcli/tests/coach_windows.ps1 -Exe .\bin\tzcli-coach.exe -Live`。


#### 从原生 MCP 服务获取计划

```powershell
.\bin\tzcli-coach.exe coach .\task.json --mcp .\mentor.mcp.exe .\expected.txt
```

只传 `task.json` 中的任务与验收条件。`expected.txt`、工作目录中的其它文件及本地模型结果不会由 TZCLI 发送给导师。只指定你信任的本地可执行文件；它是独立进程，不是沙箱。请求只调用 `coach.plan(task_id: string, task_json: string) -> string`。服务在 `structuredContent.result` 返回 JSON 字符串 `{"task_id":"原样回显","steps":["步骤"]}`。每个新任务先在独立 stdio 会话取得有效计划，然后才调用 Qwen。若本地验证失败，同一会话只收到受限的 feedback 诊断（格式错误、长度或内容不符），不接收结果原文；导师返回修订计划后 Qwen 再执行。总计最多三轮。浏览器回复不明、传输错误和无效计划都直接停，不自动重发。MCP 单次调用上限 90 秒。

回归用 `coach_mentor_fixture.tz` 是确定性假导师；`coach_windows.ps1 -Mentor .\bin\coach_mentor_fixture.mcp.exe -Live` 可验证两条独立任务通过真实本地 Qwen。其中修订测试要求第二轮通过，耗尽测试要求恰好三轮停止。


#### 通过 Browser MCP 使用网页导师

继续使用同一个 `coach ... --mcp` 入口，将服务路径换成受信任的 JSON 启动配置：
```json
{"program":"C:/nodejs/node.exe","args":["K:/work/ai/tz/examples/tzcli/browser_mentor_provider.mjs","C:/path/to/mcp-sdk/dist/esm","C:/path/to/browser-mcp/dist/index.js"]}
```

```powershell
.\bin\tzcli-coach.exe coach .\task.json --mcp .\mentor.json .\expected.txt
```

网页导师复用已安装的 Browser MCP 和 MCP SDK，每个任务开专用新标签，之后在同一对话回问。仅提交明确写入任务 JSON 的内容和验收诊断，不要在任务 JSON 写秘密。

`browser_mentor_session.mjs` 是网页适配层。只接受任务新建的标签页；必须验证确切地址、空白编辑器和页面身份。发送前再次核对同一页和草稿内容；第一轮回包确认后才绑定会话地址。关闭、串页或不能确认结果时停手；传输回执丢失时只读核对同一标签，不重发，也不使用当前焦点或旧标签兜底。

运行 `node examples/tzcli/tests/browser_mentor_isolation.mjs`，设置 `TZ_PLAYWRIGHT_CORE` 为已安装的 `playwright-core/index.mjs` 路径，`TZ_CHROME` 为 Chrome 可执行文件。可再设置 `TZ_BROWSER_MCP_ENTRY` 和 `TZ_MCP_SDK`（分别为已安装 Browser MCP 的 `dist/index.js` 和 MCP SDK 的 `dist/esm`）检查真实扩展。测试只在本机合成页面发送，不访问大模型账号。


#### 多阶段指导：通过一个检查点，再问下一步

不改变 `coach ... --mcp` 的入口。任务可增加 2～3 个按顺序验收的 `checkpoints`，并提供同数量的本地参考输出。例：

```json
{"goal":"整理 A:3, B:1, A:-3 两组库存","acceptance":["每阶段只输出要求的一行"],"checkpoints":["合并同名库存，保留零值，按名排序，格式 A=数值,B=数值","只输出库存量严格为正的名称，逗号分隔"]}
```

本地参考文件：`{"checkpoints":["A=0,B=1","B"]}`。用本轮 Windows 预览及原 Browser MCP 配置运行：

```powershell
.\bin\tzcli-coach-checkpoints.exe coach .\task.json --mcp .\bin\tzcli-coach-browser.json .\expected.json
```
TZ 先问 ChatGPT；每次只让 Qwen 执行当前检查点。TZ 通过本地验收后回到同一 ChatGPT 会话，请它决定下一个检查点的做法；失败则请它重想当前检查点。回报只有 TZ 生成的检查点状态，不会转述 Qwen 原话，不发送参考答案、产物、文件或命令。末项通过后停止，只输出最后一个检查点的产物；总上限三轮（包含失败重试），耗尽不会报告通过。这条链路不执行文件修改或 Shell 命令。
