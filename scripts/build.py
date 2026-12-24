"""Build the complete offline app using only Python's standard library."""
import base64
import gzip
import html as markup
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
ASSETS = ROOT / "web" / "assets"
SRC = ROOT / "web" / "src"
VENDOR = ROOT / "web" / "vendor" / "three"
OUT = ROOT / "701-Lab.html"
SOURCES = ("render", "trace", "layout", "model", "inventory", "tray", "tray-mesh",
           "panels", "editor", "library", "app")


def read(path):
    return path.read_text(encoding="utf-8")


def encode(path):
    return base64.b64encode(path.read_bytes()).decode("ascii")


def pack(obj):
    return json.dumps(obj, ensure_ascii=False, separators=(",", ":")).replace("<", "\\u003c")


def script(name, code):
    code = code.replace("</script", "<\\/script")
    return f'<script id="{name}">\n{code}\n</script>'


def render_html():
    def load(file):
        return json.loads(read(ASSETS / file))

    data = {key: load(name + ".json") for key, name in
            [("cams", "cameras"), ("model", "units"), ("geometry", "geometry"),
             ("materials", "surfaces")]}
    for key, name in [("mesh", "mesh.bin.gz"), ("picking", "picking.gz"), ("room", "room.gz")]:
        path = ASSETS / name
        assert gzip.decompress(path.read_bytes()), name
        data[key] = encode(path)

    data["textures"] = {
        path.stem: f"data:image/{path.suffix[1:]};base64," + encode(path)
        for path in sorted(ASSETS.iterdir(), key=lambda p: p.name.casefold()) if path.suffix in {".webp", ".png"}
    }
    data["env"] = ["data:image/jpeg;base64," + encode(ASSETS / f"env{i:02d}.jpg")
                   for i in [3, 4, 5, 6, 1, 2]]
    ids = {unit["k"] for unit in data["model"]["units"]
           if unit["type"] not in {"Child", "Obstacle"}}
    assert len(ids) == 78 and ids - {145} <= {g[0] for g in data["geometry"]["groups"]}
    assert data["geometry"]["i"] == 3 * 1370456
    vendor = read(VENDOR / "three.min.js")
    if vendor.startswith("console.warn("):
        vendor = "!" + vendor.split("\n", 1)[1]
    license_text = read(ROOT / "LICENSE")
    vendor = "/*\n" + read(VENDOR / "LICENSE") + "*/\n" + vendor
    source = "\n\n".join("// web/src/" + name + ".js\n" + read(SRC / (name + ".js"))
                           for name in SOURCES)
    bundle = "\n".join((script("three", vendor), script("assets", "const DATA=" + pack(data) + ";"),
                           script("lab", "'use strict';\n(() => {\n" + source + "\n})();")))
    html = read(SRC / "index.html").replace("/* STYLES */", read(SRC / "ui.css"))
    seed = json.loads(read(ROOT / "examples" / "矩形沙盘.json"))
    html = html.replace('id="seed" type="application/json">null',
                        'id="seed" type="application/json">' + pack(seed))
    html = html.replace("<!-- BUNDLE -->", bundle)
    html = html.replace("<!-- TERMS -->", markup.escape(license_text))
    html = html.replace("<!-- THIRD-PARTY -->", markup.escape(read(VENDOR / "LICENSE")))
    assert '<meta charset="utf-8"' in html[:200] and 'id="lab"' in html
    assert license_text.splitlines()[0] in html and '"701-inventory-1"' in html
    assert '/* STYLES */' not in html and 'id="seed" type="application/json">null' not in html
    return html.encode("utf-8")


def main():
    OUT.write_bytes(render_html())
    print(f"{OUT.name}: {OUT.stat().st_size:,} bytes")


if __name__ == "__main__":
    main()
