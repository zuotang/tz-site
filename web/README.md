# Web / HTML demos

- `paint-cards/paint_cards_web.html`：可直接在浏览器打开的 TZ Paint Cards Web 版
- 同目录 `paint_cards_web.mjs` 为生成的运行模块，需与 HTML 放在一起
- 源码：`paint-cards/paint_cards_web.tz`

重新导出：

```powershell
cd paint-cards
..\..\tz.exe build paint_cards_web.tz --release --target web
```

Web 后端是 TZ 的简化子集，不是所有原生 D3D11 能力都能在浏览器中完全还原。
