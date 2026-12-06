#!/bin/bash
# Installs the ScePaf C++ headers + stubs (vitasdk-paf-component with
# ScePaf-RE) and builds psp2cxml-tool (RCO compiler) into $WORK.
# Pinned to the commits Vita JP Overlay builds with (its tools/setup_toolchain.sh).
set -euo pipefail
: "${VITASDK:?set VITASDK}"
export PATH=$VITASDK/bin:$PATH
WORK=${WORK:-/tmp/xs-toolchain}
mkdir -p "$WORK"
ncpu=$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 2)

if [ ! -d "$VITASDK/arm-vita-eabi/include/paf/widget" ]; then
  cd "$WORK"
  [ -d vitasdk-paf-component ] || git clone -q https://github.com/Princess-of-Sleeping/vitasdk-paf-component
  cd vitasdk-paf-component
  git checkout -q 9a68b07aa2d7247a756765bf154f292cda20aed3
  rm -rf build final
  mkdir -p build && cd build
  git clone -q https://github.com/GrapheneCt/ScePaf-RE
  (cd ScePaf-RE && git checkout -q b76d6ae00516b107d37e7e8a1a16211e3b729a07 && patch -p2 < ../../vitasdk_2.patch)
  mkdir -p build_emd2yml build_libpaf
  cc -O2 -c ../libpaf/emd2yml/src/sha1.c -o build_emd2yml/sha1.o
  c++ -std=c++11 -O2 -fshort-wchar ../libpaf/emd2yml/src/main.cpp build_emd2yml/sha1.o -o build_emd2yml/emd2yml
  (cd build_libpaf && ../build_emd2yml/emd2yml > ScePaf.yml && vita-libs-gen-2 -yml=./ScePaf.yml -output=./ -cmake=true \
     && cmake . >/dev/null && make -j"$ncpu" >/dev/null)
  cd ..
  bash install.sh
  cp build/build_libpaf/*.a "$VITASDK/arm-vita-eabi/lib/"
fi

if [ ! -x "$WORK/psp2cxml-tool/mbuild/psp2cxml-tool" ]; then
  cd "$WORK"
  [ -d psp2cxml-tool ] || git clone -q https://github.com/Princess-of-Sleeping/psp2cxml-tool
  git -C psp2cxml-tool checkout -q d971a9a9892c122b4edef15d335326b2a551fec4
  cmake -S psp2cxml-tool -B psp2cxml-tool/mbuild -DCMAKE_POLICY_VERSION_MINIMUM=3.5 >/dev/null
  # its build downloads zlib, which sometimes fails: retry
  for i in 1 2 3; do
    cmake --build psp2cxml-tool/mbuild -j"$ncpu" >/dev/null && break
    [ $i = 3 ] && exit 1
    echo "psp2cxml-tool build failed, retrying ($i)"; sleep 15
  done
fi
echo "paf toolchain ready (psp2cxml-tool in $WORK/psp2cxml-tool/mbuild)"
