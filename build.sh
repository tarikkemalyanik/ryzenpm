#!/bin/bash
# Builds the ryzenpm (x86_64) binary into build/.
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p build
clang -O2 -Wall -Wextra -arch x86_64 -mmacosx-version-min=12.0 \
  -o build/ryzenpm src/ryzenpm.c -framework IOKit
echo "built build/ryzenpm"
