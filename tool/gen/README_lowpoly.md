# Low-poly 舰体：JSON spec → 确定性 builder

这套工作流把「舰体造型」和「几何生成」分开：JSON 只描述体块、台阶、附件和配色，
`build_titan_lowpoly.py` 用同一套 `kit.py` 图元确定性地建 mesh、导出 glb、渲染预览。
它**不会**写 `assets/models/titan_py.glb`，也不改任何游戏代码，可以安全地用来做方案比较。

## 文件

| 文件 | 作用 |
|---|---|
| `tool/gen/titan_lowpoly_specs.json` | 全部 variant 的数据（A–D），当前推荐 B |
| `tool/gen/build_titan_lowpoly.py` | 读 spec、建 mesh、导出 `build/titan_lowpoly/<id>.glb`、渲染预览 |
| `tool/gen/make_titan_lowpoly_gallery.py` | 把预览图拼成自包含 HTML 画廊（深色） |
| `tool/gen/kit.py` | 共享的 bpy 图元与材质/导出工具（与 ship / titan 共用） |

## 运行

在 Windows 宿主机（WSL 里直接调也行）：

```bat
blender.exe --background --python D:\code\Alcubierre\tool\gen\build_titan_lowpoly.py
python tool/gen/make_titan_lowpoly_gallery.py
```

输出在 `build/titan_lowpoly/`：

- `<id>.glb`：只用于预览/比较，不接游戏
- `<id>_silhouette_{side,top,front}.png`：360 px 白剪影
- `<id>_{three_quarter,stern_quarter,bow_quarter,top_three_quarter}.png`：黏土图
- `<id>_palette.png`、`<id>_palette_top_three_quarter.png`：配色图
- `gallery_lowpoly.html`：全部 variant 的画廊

## Spec 结构

```json
{
  "variants": [{
    "id": "B",
    "title": "Stepped beveled",
    "note": "一句话设计意图",
    "section": "spar | low6 | beveled",
    "rings": [[y, half_w, top, bottom], ...],
    "deck": {"x": 0, "z": 70, "y0": 140, "y1": 300,
             "half_w": 55, "top": 12, "bottom": 10, "material": "plate"},
    "hangars": [{"side": 1, "y0": 40, "y1": 140, "z0": -16, "z1": 16}],
    "features": [{"name": "citadel", "anchor": "top", "x": 0, "z_offset": -4,
                   "y0": -220, "y1": -20, "half_w": 50, "top": 26,
                   "bottom": 10, "end_scale": 0.55, "material": "olive"}],
    "engines": [{"x": -58, "z": 30, "y0": -470, "y1": -512, "r0": 24, "r1": 30}],
    "aperture": {"y": 495, "z": 5, "r_out": 30, "r_in": 18}
  }]
}
```

### 字段

- **section**：截面类型。`spar` 是 8 点平顶/直舷；`low6` 是 6 点平顶/垂直舷（偏火柴盒）；
  `beveled` 是 10 点斜肩/尖舷/斜龙骨（B 用的，当前最接近低模精髓）。
- **rings**：沿舰轴（Y）的截面，`[y, half_w, top, bottom]`。相邻环的落差就是台阶；
  40 u 左右的斜过渡能避免「垂直大墙」。
- **deck**：可选的一层甲板/舱段，用 `pod` 建；`material` 取下面调色板键名。
- **hangars**：两舷机库门的位置；builder 会按该 y 处的壳宽自动贴到舷侧。
- **features**：通用块体，`anchor` 决定如何贴到壳体：
  - `top`：`x` + `z_offset`（相对该 y 的壳顶）
  - `bottom`：`x` + `z_offset`（相对壳底）
  - `side`：`side`（±1）+ `offset`（相对壳宽）+ `z`
  - `center`：`x` / `z` 绝对值（用于发动机框等）
- **engines**：沿 Y 的 `bell`，`y0/y1` 是喉/口，`r0/r1` 是半径。
- **aperture**：艏部环 + 喉核；`null` 表示不要。
- **material**：`hull / plate / olive / rust / dark / glow`，调色板在 builder 顶部。

## 低模规则（当前方向）

1. **避免大型火柴盒**：块体要有肩部/舷侧/龙骨的斜面；台阶用 30–40 u 斜过渡，不做垂直高墙。
2. **不要过度圆润**：保持硬台阶和大平面，不做 17 环平滑放样（C 的问题）。
3. **硬台阶 + 斜面**：B 的 10 点倒角截面是当前基准；A 偏火柴盒，C 过圆，D 偏车厢。
4. **大色块**：枪灰底 + 橄榄叠甲 + 锈色艏艉 + 暗色机库 + 橙色灯带；不要零散小灯点。
5. **少而大的附件**：斜端舰岛、侧舱、发动机框、四喷口；不要细杆/贴条/小件。
6. 长度按 1000 u 设计；`model_object` 会按 `target_length` 缩放。

## 当前状态

- **B 是当前选择**：10 点倒角截面、14 环、40 u 斜台阶、282×1015×162、约 1786 面；
  配色侧视/侧艉已读成太空舰。
- A（6 点宽甲板）偏火柴盒，C（艏低艉高）过圆，D（平甲板）偏车厢，仅作对照。
- 游戏里仍是 v6：`assets/models/titan_py.glb` 未被这套流程改动。
- 接入前还要：给 B 补 9 个 hardpoint、由 builder 打印居中坐标并更新
  `lib/ship/ship_class.cpp`，再做 15 km / 630×82 px 实机确认。
