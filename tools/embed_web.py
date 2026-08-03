#!/usr/bin/env python3
"""Sinh include/web_assets.h từ các file trong web_source/."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "web_source"
OUTPUT = ROOT / "include" / "web_assets.h"

ASSETS = [
    ("INDEX_HTML", SOURCE / "index.html", "WEB_INDEX_7F3A"),
    ("STYLES_CSS", SOURCE / "styles.css", "WEB_STYLE_8B2C"),
    ("APP_JS", SOURCE / "app.js", "WEB_SCRIPT_9D4E"),
]


def main() -> None:
    OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    parts = [
        "#pragma once\n",
        "#include <Arduino.h>\n\n",
        "// File tự sinh bởi tools/embed_web.py. Không sửa trực tiếp.\n\n",
    ]
    for symbol, path, delimiter in ASSETS:
        content = path.read_text(encoding="utf-8").replace("\r\n", "\n")
        closing = f"){delimiter}\""
        if closing in content:
            raise RuntimeError(f"Delimiter {delimiter} xuất hiện trong {path.name}")
        parts.append(f"const char {symbol}[] PROGMEM = R\"{delimiter}({content}){delimiter}\";\n\n")
    generated = "".join(parts)
    if OUTPUT.exists() and OUTPUT.read_text(encoding="utf-8") == generated:
        print(f"Up to date: {OUTPUT} ({OUTPUT.stat().st_size:,} bytes)")
        return

    OUTPUT.write_text(generated, encoding="utf-8")
    print(f"Generated: {OUTPUT} ({OUTPUT.stat().st_size:,} bytes)")


if __name__ == "__main__":
    main()
