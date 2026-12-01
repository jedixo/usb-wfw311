#!/bin/bash
# build.sh [WORKDIR]: USB.386, WINMOUSE.DRV, WINWHEEL.EXE and USBTREE.EXE (src\: WINUSB 1.2 with the changes
# listed in README.TXT). Open Watcom v2 (WATCOM_DIR) and NASM (NASM_DIR), Git Bash.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
W=${1:-${TEMP:-/tmp}/usbwork}
rm -rf "$W"; mkdir -p "$W"
cp -r "$HERE/src" "$W/src"
sed -e 's|^SRC=$(cd "$(dirname "$0")" \&\& pwd)|SRC=$(cd "$(dirname "$0")" \&\& pwd -W)|' -e 's/\bpython3\b/python/g' \
    "$W/src/build.sh" > "$W/src/build_win.sh"
WAT=$(cygpath -u "${WATCOM_DIR:-/c/WATCOM}")
export WATCOM=$(cygpath -w "$WAT")
export PATH=$WAT/binnt64:$WAT/binnt:$(cygpath -u "${NASM_DIR:-/c/NASM}"):$PATH
cd "$W/src"
WW=$(pwd -W)
PKGS=usb OBJ=$WW/../obj OUT=$WW/../built bash build_win.sh > "$W/build.log" 2>&1 || { tail -20 "$W/build.log"; exit 1; }
cp "$W/built/WIN3X/WINUSB.386" "$HERE/USB.386"
cp "$W/built/WIN3X/WINMOUSE.DRV" "$W/built/WIN3X/WINWHEEL.EXE" "$W/built/WIN3X/USBTREE.EXE" "$HERE/"
echo "built: USB.386 WINMOUSE.DRV WINWHEEL.EXE USBTREE.EXE"
