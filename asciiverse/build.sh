#!/bin/sh
# Builds Lexter into out/: the seven sources in one compiler run (one
# process, so no parallel jobs to limit), with asciiverse/config.h instead
# of the 2001 configure script. The compiler, flags and curses library come
# from the environment, so one script serves every target (see
# .github/workflows/release.yml):
#
#   asciiverse/build.sh                                       # Linux
#   LDFLAGS="-static -s" asciiverse/build.sh                  # Alpine, static
#   CURSES_LIBS=-lncurses CFLAGS="-O2 -arch arm64" \
#     LDFLAGS="-arch arm64" asciiverse/build.sh               # macOS
#
# The dictionaries are copied beside the binary (out/dict.en, out/dict.fr).
set -eu
cd "$(dirname "$0")/.."
CC="${CC:-cc}"
CFLAGS="${CFLAGS:--O2}"
LDFLAGS="${LDFLAGS:-}"
CURSES_LIBS="${CURSES_LIBS:--lncursesw}"
mkdir -p out
rm -f out/lexter out/lexter.exe
if [ -n "${MSYSTEM:-}" ]; then
  # Windows (MSYS2): against PDCurses in the console, linked statically
  # (asciiverse/win-pdcurses.sh); asciiverse/win/ stands in for the POSIX
  # headers and calls MinGW lacks (lexter-win.h: binary files, the score
  # file's locks through LockFileEx, 31-bit random())
  sh asciiverse/win-pdcurses.sh
  pdc=$(cygpath -m "$PWD/build/pdcurses"); aw=$(cygpath -m "$PWD/asciiverse")
  CURSES_LIBS="$pdc/pdcurses.a"
  CFLAGS="$CFLAGS -DPDC_WIDE -DPDC_FORCE_UTF8 -I$pdc -I$aw/win -include $aw/win-compat.h -include $aw/win/lexter-win.h"
  LDFLAGS="-static -s"
  out=out/lexter.exe
else
  out=out/lexter
fi
# shellcheck disable=SC2086
nice -n 10 $CC -std=gnu99 -Wall $CFLAGS -Iasciiverse -Isrc -o "$out" \
  src/lexter.c src/words.c src/dict.c src/text.c src/list.c src/scores.c src/lang.c src/paths.c \
  $CURSES_LIBS $LDFLAGS
cp data/dict.en data/dict.fr out/
sed -e 's|@datadir@/lexter|/usr/share/lexter|g' \
  -e 's|@VERSION@|1.0.3|g' src/lexter.6.in > out/lexter.6
echo "built lexter"
