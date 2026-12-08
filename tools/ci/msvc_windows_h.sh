#!/bin/sh
# MSVC builds see <windows.h> wherever retro_atomic.h is reached (through
# file_stream.h and vfs.h); its macros (far, near, ALTERNATE, ...) break
# MAME sources.  GCC does not pull it in, so the MinGW lanes miss this:
# list every TU that reaches retro_atomic.h and compile it with
# <windows.h> forced in, as MSVC sees it.
#
# usage: tools/ci/msvc_windows_h.sh [mingw-gcc]   (run from the repo root)

CC=${1:-x86_64-w64-mingw32-gcc}
JOBS=${JOBS:-$(nproc 2>/dev/null || echo 2)}
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT

printf 'print-%%:\n\t@echo $($*)\n' > "$TMP/print.mk"
MK="make -s -f Makefile -f $TMP/print.mk platform=win CC=$CC"
$MK print-OBJECTS | tr ' ' '\n' | sed -n 's/\.o$/.c/p' > "$TMP/srcs" || exit 1
$MK print-CFLAGS | sed 's/-DGIT_VERSION=[^ ]*\( [^ ]*"\)\{0,1\}//' > "$TMP/cflags" || exit 1
[ -s "$TMP/srcs" ] || { echo "no sources found"; exit 1; }

export CC TMP
xargs -P "$JOBS" -I{} sh -c '
	$CC -M {} $(cat "$TMP/cflags") 2>/dev/null | grep -q "retro_atomic\.h" || exit 0
	echo {} >> "$TMP/reached"
	$CC -fsyntax-only -w -include windows.h {} $(cat "$TMP/cflags") \
		> "$TMP/log.$$" 2>&1 || { echo "FAIL: {}"; grep error "$TMP/log.$$" | head -5; echo {} >> "$TMP/failed"; }
	rm -f "$TMP/log.$$"' < "$TMP/srcs"

echo "$(wc -l < "$TMP/reached" 2>/dev/null || echo 0) of $(wc -l < "$TMP/srcs") TUs reach retro_atomic.h"
if [ -s "$TMP/failed" ]; then
	echo "$(wc -l < "$TMP/failed") TU(s) break with <windows.h>, as on MSVC"
	exit 1
fi
echo "OK"
