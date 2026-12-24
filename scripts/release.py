"""Check the distributable tree. Only explicitly listed inputs enter the ZIP."""

import argparse
import hashlib
import json
import re
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo

from build import OUT, ROOT, render_html

FILES = """
.editorconfig .gitattributes .gitignore .prettierignore .prettierrc.json
.github/workflows/check.yml README.md LICENSE THIRD_PARTY_NOTICES.md CONTRIBUTING.md
package.json package-lock.json 701-Lab.html
pull_request_template.md
docs/readme/701-lab.gif
docs/readme/701-lab.png
docs/readme/ASSETS.md
docs/readme/l-shape.png
docs/readme/library.png
docs/readme/offline.png
docs/readme/overview.png
docs/readme/rails.png
docs/readme/rectangle.png
docs/readme/sand.png
docs/readme/ue5.png
docs/ue5.md docs/layout-format.md docs/browser.png docs/ue5.png
docs/rig.png docs/library.png docs/PRIVACY.md
examples/矩形沙盘.json examples/机械臂实验区.json
scripts/build.py scripts/release.py scripts/materials.cjs scripts/checked-assets.json tests/offline.cjs
web/vendor/three/LICENSE web/vendor/three/three.min.js
ue5/Lab701Live.uproject ue5/Build.cmd ue5/Engine.cmd ue5/Play.cmd ue5/Test.cmd
ue5/Config/DefaultEngine.ini ue5/Config/DefaultGame.ini ue5/Config/DefaultInput.ini
""".split()
GROUPS = {
    "web/src": {".html", ".css", ".js"},
    "web/assets": {".jpg", ".png", ".webp", ".json", ".gz"},
    "ue5/Content/Lab": {".uasset", ".umap", ".ubulk", ".uexp"},
    "ue5/Source": {".cpp", ".inl", ".h", ".cs"},
}
TEXT = {
    ".html", ".css", ".js", ".cjs", ".cpp", ".inl", ".h", ".cs", ".py",
    ".cmd", ".ini", ".json", ".uproject", ".md", ".yml",
}
PRIVATE = re.compile(
    r"(?im)^(?:\s*SecurityToken\s*=\s*\S+)|(?:[A-Z]:[\\/](?:Users|Documents and Settings)[\\/])"
)


def inputs():
    files = {ROOT / path for path in FILES}
    for folder, extensions in GROUPS.items():
        files.update(p for p in (ROOT / folder).rglob("*") if p.suffix in extensions)
    for path in sorted(files):
        if path.is_symlink() or not path.resolve().is_relative_to(ROOT):
            raise ValueError(f"Untrusted path: {path}")
        if not path.is_file() or not (0 < path.stat().st_size < 100 * 1024**2):
            raise ValueError(f"Missing, empty or oversized: {path}")
        if path.suffix in TEXT:
            text = path.read_text(encoding="utf8")
            if PRIVATE.search(text):
                raise ValueError(f"Remove personal paths or generated device tokens from {path}")
        yield path


def check(files):
    # Check the reviewed binary assets separately. A reference texture may contain
    # a whole photograph, even if the mapped surface uses only a few pixels.
    reviewed = json.loads((ROOT / "scripts/checked-assets.json").read_text(encoding="utf8"))
    current = {
        p.relative_to(ROOT).as_posix(): hashlib.sha256(p.read_bytes()).hexdigest()
        for p in files if p.suffix in {".gz", ".uasset", ".umap", ".ubulk", ".uexp", ".png", ".webp", ".jpg", ".gif"}
    }
    if reviewed != current:
        changed = sorted(k for k in set(reviewed) | set(current) if reviewed.get(k) != current.get(k))
        raise ValueError(f"Review changed assets for privacy before packaging: {changed[:10]}")
    if OUT.read_bytes() != render_html():
        raise ValueError("Rebuild 701-Lab.html with python scripts/build.py")
    if ROOT / "ue5/Content/Lab/L_701_Interactive.umap" not in files:
        raise ValueError("Missing startup map")
    for example in (ROOT / "examples").glob("*.json"):
        scene = json.loads(example.read_text(encoding="utf-8-sig"))
        if scene["scene"] != "701-inventory-1" or len(scene["units"]) != 754:
            raise ValueError(f"Incompatible example: {example}")
    for path in files:
        if path.suffix == ".md":
            contents = path.read_text(encoding="utf8")
            links = re.findall(r"\]\(([^)]+)\)", contents)
            links.extend(re.findall(r'<(?:img|a)\b[^>]*?\b(?:src|href)="([^"]+)"', contents))
            for url in links:
                if "://" not in url and not (path.parent / url.split("#")[0]).exists():
                    raise ValueError(f"Broken link in {path.name}: {url}")
    print(f"Checked {len(files)} files, {sum(f.stat().st_size for f in files):,} bytes")


def package(files, dest: Path):
    dest.parent.mkdir(parents=True, exist_ok=True)
    with ZipFile(dest, "w", compression=ZIP_DEFLATED, compresslevel=6) as archive:
        for path in files:
            key = "701-Lab/" + path.relative_to(ROOT).as_posix()
            info = ZipInfo(key, date_time=(2026, 1, 1, 0, 0, 0))
            info.create_system = 3
            info.external_attr = 0o100644 << 16
            archive.writestr(info, path.read_bytes(), compress_type=ZIP_DEFLATED)
    with ZipFile(dest) as archive:
        if len(archive.infolist()) != len(files) or archive.testzip() is not None:
            raise ValueError("Archive integrity check failed")
        for path in files:
            if archive.read("701-Lab/" + path.relative_to(ROOT).as_posix()) != path.read_bytes():
                raise ValueError(f"Archive mismatch: {path}")
    digest = hashlib.sha256(dest.read_bytes()).hexdigest()
    dest.with_suffix(".zip.sha256").write_text(f"{digest}  {dest.name}\n", encoding="ascii")
    print(f"ZIP verified: {dest.name} ({dest.stat().st_size:,} bytes)\nSHA-256 {digest}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="check inputs without producing a ZIP")
    args = parser.parse_args()
    release_files = list(inputs())
    check(release_files)
    if not args.check:
        package(release_files, ROOT / ".qa" / "releases" / "701-Lab-Share.zip")
