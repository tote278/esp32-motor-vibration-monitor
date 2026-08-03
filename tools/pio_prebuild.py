"""Tự động nhúng HTML/CSS/JavaScript trước mỗi lần PlatformIO build."""

Import("env")

import sys
from pathlib import Path

sys.dont_write_bytecode = True
project_dir = Path(env.subst("$PROJECT_DIR"))
sys.path.insert(0, str(project_dir / "tools"))

from embed_web import main

main()
