#!/bin/sh
# Builds every game into out/: each asciiverse/build/<game>.sh compiles one
# game with the compiler, flags and curses library from the environment,
# so one script serves every target (see .github/workflows/release.yml):
#
#   asciiverse/build.sh                                   # Debian, Ubuntu
#   LIBS=-lncursesw LDFLAGS=-static asciiverse/build.sh   # Alpine, static
#   CC="cc -arch arm64" HOST_CC=cc LIBS=-lncurses asciiverse/build.sh  # macOS
#   CC=gcc asciiverse/build.sh                     # Windows, in MSYS2
#
# compat/ supplies what the games expect from NetBSD's own headers and libc.
set -eu
cd "$(dirname "$0")/.."
export CC="${CC:-cc}"
root=$PWD
skip=
if [ -n "${MSYSTEM:-}" ]; then
  # Windows: the curses games against PDCurses (asciiverse/win-pdcurses.sh),
  # the others through the console's VT sequences; compat/win/ stands in
  # for the POSIX headers MinGW lacks and compat/win.c (pulled in by
  # compat.c) for the calls. Linked statically. Paths in Windows form, for
  # the native compiler. hunt is not built here (PATCHES.md).
  sh asciiverse/win-pdcurses.sh
  root=$(cygpath -m "$PWD")
  pdc="$root/build/pdcurses"
  export HOST_CC="${HOST_CC:-$CC}"
  CFLAGS="${CFLAGS:--O2} -DPDC_WIDE -DPDC_FORCE_UTF8 -I$pdc -I$root/compat/win"
  export LDFLAGS="${LDFLAGS:--static}"
  export LIBS="${LIBS:-$pdc/pdcurses.a}"
  export WARP_TERMLIB="${WARP_TERMLIB:--lpthread}"
  skip=hunt
fi
# -fwrapv: old code overflows signed integers on purpose (rogue's random
# numbers)
export CFLAGS="${CFLAGS:--O2} -fwrapv -std=gnu99 -include $root/compat/compat.h -I$root/compat -idirafter $root/compat/fallback -Wno-unused-result"
export LDFLAGS="${LDFLAGS:-}"
export LIBS="${LIBS:--lncursesw}"
export OUT="$root/out"
export COMPAT="$root/compat/compat.c"
mkdir -p out
for s in asciiverse/build/*.sh; do
  case " $skip " in *" $(basename "$s" .sh) "*) echo "not built here: $s"; continue ;; esac
  sh -eu "$s"
done
