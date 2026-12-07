"""Compose the low-poly Titan previews into a self-contained dark gallery."""

import base64
import os

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", "..", "build", "titan_lowpoly"))
OUT = os.path.join(ROOT, "gallery_lowpoly.html")

VARIANTS = [
    ("B", "Stepped beveled", "10 点倒角截面 / 三段大块 + 40 u 斜台阶 / 斜端舰岛 / 加厚发动机墙；当前最接近低模精髓"),
    ("A", "Hammerhead low-poly", "6 点截面 + 双宽甲板 + 舰岛；偏火柴盒"),
    ("C", "Rising dreadnought", "艏低艉高；过于圆润"),
    ("D", "Industrial carrier", "宽平艏 / 平甲板 / 右舷舰岛；偏车厢"),
]

IMAGES = [
    ("palette", "配色侧 3/4（主判据）"),
    ("stern_quarter", "黏土侧艉 3/4"),
    ("palette_top_three_quarter", "配色俯视 3/4"),
    ("top_three_quarter", "黏土俯视 3/4"),
    ("silhouette_side", "侧视剪影"),
    ("silhouette_top", "俯视剪影"),
]


def data_uri(path):
    with open(path, "rb") as handle:
        return "data:image/png;base64," + base64.b64encode(handle.read()).decode("ascii")


cards = []
for vid, title, note in VARIANTS:
    figures = []
    for name, caption in IMAGES:
        path = os.path.join(ROOT, "%s_%s.png" % (vid, name))
        figures.append(
            '<figure><img src="%s" alt="%s %s"><figcaption>%s</figcaption></figure>'
            % (data_uri(path), vid, name, caption)
        )
    cards.append(
        '<section class="card"><header><b>%s</b><h2>%s</h2><p>%s</p></header>'
        '<div class="shots">%s</div></section>' % (vid, title, note, "".join(figures))
    )

html = """
<style>
  :root { color-scheme: dark; }
  body { margin:0; background:#0a0d11; color:#d6dee8;
         font:14px/1.5 ui-monospace, SFMono-Regular, Menlo, monospace; }
  main { max-width:1180px; margin:0 auto; padding:30px 18px 60px; }
  h1 { margin:0 0 6px; font-size:22px; color:#eef4fb; }
  .warn { border:1px solid #6b4b1f; background:#1b1408; color:#e7c47a;
          padding:10px 12px; border-radius:8px; margin:14px 0 26px; }
  .card { border:1px solid #1e2833; background:#10151c; border-radius:10px;
          padding:16px; margin:0 0 22px; }
  .card header { display:flex; flex-wrap:wrap; align-items:baseline; gap:10px; }
  .card header b { color:#00ddff; font-size:18px; }
  .card h2 { margin:0; font-size:16px; color:#eef4fb; font-weight:500; }
  .card p { margin:0; color:#8d99a8; font-size:12px; }
  .shots { display:grid; grid-template-columns:repeat(auto-fit,minmax(240px,1fr));
           gap:12px; margin-top:12px; }
  figure { margin:0; background:#0b0f14; border:1px solid #1a222c; border-radius:6px;
           overflow:hidden; }
  img { display:block; width:100%; height:auto; background:#0b0f14;
        image-rendering:auto; }
  figure:nth-child(n+4) img { image-rendering:pixelated; }
  figcaption { padding:6px 8px; color:#8d99a8; font-size:11px; }
</style>
<main>
  <h1>泰坦低模工业风 — 体块研究</h1>
  <p>JSON 描述 → 确定性 builder；4 个 variant，每个只做壳体 + 甲板 + 侧舱 + 舰岛 + 四喷口 + 舷窗灯。<br>
     几何：1000 u 长，约 2k 面；未替换 assets/models/titan_py.glb。</p>
  <div class="warn"><b>当前判断：</b>B 是当前选择——硬台阶 + 10 点倒角截面，既避免火柴盒也不圆润；
      配色侧视/侧艉已经读成太空舰。A 偏火柴盒，C 过圆，D 偏车厢；v6 仍在游戏里，未替换。</div>
  __CARDS__
</main>
"""

html = html.replace("__CARDS__", "".join(cards))
with open(OUT, "w", encoding="utf-8") as handle:
    handle.write(html)
print(OUT, os.path.getsize(OUT))
