#!/bin/bash
# Local build, same steps as CI. From repo root in Git Bash:  bash scripts/build.sh [shell|probe]
# Needs Docker + the volume xmbshell-toolchain (paf-install, psp2cxml-tool; see tools/setup_paf.sh).
set -e
cd "$(dirname "$0")/.."
T=${1:-shell}
MSYS_NO_PATHCONV=1 docker run --rm -v "$(pwd -W 2>/dev/null || pwd):/src" \
  -v xmbshell-toolchain:/src/.toolchain -w /src vitasdk/vitasdk:latest bash -c "
set -eo pipefail
cp -r .toolchain/paf-install/include/* \$VITASDK/arm-vita-eabi/include/
cp .toolchain/paf-install/lib/*.a \$VITASDK/arm-vita-eabi/lib/
export PATH=/src/.toolchain/psp2cxml-tool/mbuild:\$PATH
cmake -S $T -B build/$T > /dev/null
cmake --build build/$T 2>&1 | grep -E 'error|warning: unused|Built target|SELF' | grep -v strict-aliasing | tail -n 25
ls -l build/$T/*.suprx"
