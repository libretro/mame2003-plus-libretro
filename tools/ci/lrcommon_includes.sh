#!/bin/sh
# Every <...> include reached from the libretro-common sources the core
# builds must exist in src/libretro-common/include, whatever platform #if
# guards it; Linux and MinGW builds alone never see the console branches.
L=src/libretro-common
grep -oE '\$\(LIBRETRO_COMM_DIR\)/[^ \\]+\.(c|cpp)' Makefile.common |
	sed "s|\$(LIBRETRO_COMM_DIR)|$L|" | sort -u > /tmp/lrc_seen.$$
todo=$(cat /tmp/lrc_seen.$$); rc=0
while [ -n "$todo" ]; do
	next=""
	for f in $todo; do
		for h in $(grep -hoE '#[[:space:]]*include[[:space:]]*<[^>]+>' "$f" |
				sed -E 's/.*<([^>]+)>/\1/'); do
			case $h in
			retro_*|libretro*|compat/*|file/*|streams/*|vfs/*|string/*|encodings/*|lists/*|rthreads/*|features/*|memmap.h|boolean.h|defines/*|formats/*|audio/*|net/*|queues/*|array/*|hash/*|7z/*|libchdr/*|cdrom/*|clamping.h|filters.h|glsym/*|gfx/*|math/*|media/*|utils/*|verbosity.h|dynamic/*|playlists/*|lrc_hash.h|retro_endianness.h)
				t=$L/include/$h
				if [ ! -f "$t" ]; then
					echo "MISSING: <$h> from $f"; rc=1
				elif ! grep -qx "$t" /tmp/lrc_seen.$$; then
					echo "$t" >> /tmp/lrc_seen.$$; next="$next $t"
				fi;;
			esac
		done
	done
	todo=$next
done
rm -f /tmp/lrc_seen.$$
[ $rc = 0 ] && echo OK
exit $rc
