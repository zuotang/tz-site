# Lumen UI — Web / HTML

直接由 `release/demos/lumen-ui/src/main.tz`（与原生版相同的 `.tz` 源码）导出，不是单独的 Web 重写版。

- 打开 `index.html` 或 `lumen_ui.html`；部署到 GitHub Pages 时把 HTML、`lumen_ui.mjs` 和 `assets/` 一起上传。
- 所有可见 UI 均由 Canvas 绘制，玻璃折射使用 WebGPU/WGSL 透镜着色路径。
- 背景图片单独放在 `assets/` 目录，通过外部 URL 加载，不 base64 写进 HTML；`assets/assets.js` 仅用于 `file://` 离线打开时的浏览器回退。
- 切换背景：点击右上角设置齿轮 → `预设 · 深空` / `预设 · 星云` / `预设 · 视频`；`选择背景图片` 打开浏览器文件选择器选择本地图片，`恢复默认背景` 返回默认光斑。
- 重新导出：

```powershell
cd release\demos\lumen-ui\src
..\..\..	z.exe build main.tz --release --target web --external-assets ^
  --asset bg_download=assets/bg_download.jpg ^
  --asset bg_images=assets/bg_images.jpg ^
  --asset bg_video=assets/bg_video.mp4
```

把生成的 `main.mjs` / `main.html` 重命名为 `lumen_ui.mjs` / `lumen_ui.html`，并把生成的 `assets/` 一起放入本目录。
