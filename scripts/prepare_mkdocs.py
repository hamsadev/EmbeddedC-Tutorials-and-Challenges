"""Stage documentation sources into build-docs/ so MkDocs never uses docs_dir='.'."""

from __future__ import annotations

import shutil
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
STAGE_DIR = ROOT / "build-docs"


def stage_docs() -> None:
    if STAGE_DIR.exists():
        shutil.rmtree(STAGE_DIR)
    STAGE_DIR.mkdir(parents=True, exist_ok=True)

    for fname in ("README.md", "STYLE_GUIDE.md", "LICENSE.md"):
        src = ROOT / fname
        if src.is_file():
            shutil.copy2(src, STAGE_DIR / fname)

    assets_src = ROOT / "docs_assets"
    if assets_src.is_dir():
        shutil.copytree(assets_src, STAGE_DIR / "docs_assets")

    for mod_readme in sorted((ROOT / "modules").glob("*/README.md")):
        rel = mod_readme.relative_to(ROOT)
        dest = STAGE_DIR / rel
        dest.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(mod_readme, dest)

    for diagram in sorted((ROOT / "modules").glob("*/avr/*/diagram.json")):
        rel = diagram.relative_to(ROOT)
        dest = STAGE_DIR / rel
        dest.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(diagram, dest)

    print(f"Staged MkDocs sources into {STAGE_DIR}")


if __name__ == "__main__":
    stage_docs()
