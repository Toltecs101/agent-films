#!/bin/bash
set -euo pipefail
mkdir -p review
test -f globe.dat || { echo 'Run the planet generator first'; exit 1; }
tmpdir=$(mktemp -d)
trap 'rm -rf "$tmpdir"' EXIT
for t in 26.9 0 44.4 35.6 0 26.9 35.6 44.4; do
  ./movie 432 "$t" "$tmpdir/frame.ppm"
  echo "$t $(sha256sum "$tmpdir/frame.ppm" | cut -d' ' -f1)"
done | tee review/hash.txt
test "$(cut -d' ' -f2 review/hash.txt | sort -u | wc -l)" = "4"
