#!/bin/sh
# Packs each game into its own archive for av: dist/<id>-<target>.tar.gz
# (.zip for Windows), from the list in asciiverse/archive/<id>.txt: one
# file per line, relative to the repo root, all placed side by side at the
# top of the archive; "src -> name" renames. Binaries listed as out/<name>
# get .exe on Windows.
#
#   asciiverse/package.sh x86_64-unknown-linux-musl
set -eu
cd "$(dirname "$0")/.."
target="$1"
case "$target" in *windows*) exe=.exe ;; *) exe= ;; esac
mkdir -p dist
for list in asciiverse/archive/*.txt; do
  id=$(basename "$list" .txt)
  # a game the build leaves out on this platform (hunt on Windows)
  first=$(grep -v '^#' "$list" | grep -m1 '^out/' | cut -d' ' -f1)
  if [ -n "$first" ] && [ ! -e "$first" ] && [ ! -e "$first$exe" ]; then
    echo "no $first: $id not packaged for $target"
    continue
  fi
  stage="stage/$id"
  rm -rf "$stage" && mkdir -p "$stage"
  grep -v '^#' "$list" | while read -r src arrow name; do
    [ -n "$src" ] || continue
    case "$src" in out/*) [ -f "$src$exe" ] && src="$src$exe" ;; esac
    if [ "$arrow" = "->" ]; then cp "$src" "$stage/$name"; else cp "$src" "$stage/"; fi
  done
  if [ -n "$exe" ]; then
    (cd "$stage" && zip -qr "../../dist/$id-$target.zip" .)
  else
    tar -czf "dist/$id-$target.tar.gz" -C "$stage" .
  fi
done
ls dist
