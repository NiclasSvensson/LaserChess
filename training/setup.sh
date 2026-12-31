#!/bin/sh
# Creates the Python environment in training/venv, and builds the C++ code that
# the training uses. Run it again after changing C++ code in src/core, src/ai or
# training.
set -e
cd "$(dirname "$0")"

if [ ! -x venv/bin/pip ]; then
    # Ubuntu's Python has no pip for new environments unless python3-venv is
    # installed, but then the pip from python3-pip can be used
    python3 -m venv venv 2>/dev/null || {
        python3 -m venv --without-pip --clear venv
        pip3 --python venv/bin/python install pip
    }
fi

# The downloads are several GB, which may not fit in /tmp
mkdir -p build/tmp
TMPDIR="$PWD/build/tmp" venv/bin/pip install -r requirements.txt

cmake -S . -B build -DPython_EXECUTABLE="$PWD/venv/bin/python"
cmake --build build -j 2
build/test_rules
venv/bin/python test_network.py
