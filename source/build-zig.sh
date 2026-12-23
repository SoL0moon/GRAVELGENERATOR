#!/bin/sh
# Builds build/gravelfeeder.dll without Visual Studio, on Linux, macOS or Windows (Git Bash): pip install ziglang==0.13.0
# The released DLLs were built this way. build.bat does the same with MSVC.
set -e
cd "$(dirname "$0")"
mkdir -p build
python3 -m ziglang c++ -target x86_64-windows-gnu -O2 -std=c++20 -fms-extensions -DNDEBUG -Isdk \
  src/gravelfeeder.cpp src/game8bc.cpp src/keem_host.cpp -shared -o build/gravelfeeder.dll -s
echo "built build/gravelfeeder.dll"
