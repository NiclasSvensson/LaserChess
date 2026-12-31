"""The C++ code in src/ai, as a Python module. setup.sh builds it."""

import os
import sys
from pathlib import Path

# Lets the processor rest while the graphics card works
os.environ.setdefault("OMP_WAIT_POLICY", "passive")

sys.path.insert(0, str(Path(__file__).parent/"build"))
try:
    from laserchess import *  # noqa: F401,F403
except ImportError as error:
    raise SystemExit(f"The C++ module is missing ({error}). Run training/setup.sh first.")
