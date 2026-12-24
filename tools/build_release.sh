#!/bin/sh
# Bebux's release packages, Spanish and English: tools/build_release.sh VERSION
#   build/release-assets/bebux-VERSION.fwsc      the Spanish build (the site's installer writes this one)
#   build/release-assets/bebux-en-VERSION.fwsc   the English build (BEBUX_EN), the same firmware in English
#   build/release-assets/firmware.json           the firmware described for hubs (base/docs/FIRMWARE-JSON.md)
# Needs the toolchain (base/tools/setup_toolchain.sh) and fm1-base's Python (uv sync --project base).
set -eu
V="${1:?usage: tools/build_release.sh VERSION}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
PY="${PYTHON:-$ROOT/base/.venv/bin/python}"
OUT="$ROOT/build/release-assets"
rm -rf "$OUT" && mkdir -p "$OUT"

"$PY" "$ROOT/base/tools/build.py" "$ROOT/app" --release "$V"
cp "$ROOT/app/build/bebux-$V.fwsc" "$OUT/"
cp "$ROOT/firmware.json" "$OUT/"

# English: the same app with BEBUX_EN defined, in a copy inside the repository (build/en/app)
EN="$ROOT/build/en"
rm -rf "$EN" && mkdir -p "$EN"
cp -R "$ROOT/app" "$EN/app"
rm -rf "$EN/app/build"
mkdir -p "$EN/docs/img" && cp "$ROOT/docs/img/screen-playing.png" "$EN/docs/img/"   # (the hub's screenshot, from the copy's root)
{ echo "#define BEBUX_EN"; cat "$ROOT/app/app.c"; } > "$EN/app/app.c"
"$PY" "$ROOT/base/tools/build.py" "$EN/app" --release "$V"
cp "$EN/app/build/bebux-$V.fwsc" "$OUT/bebux-en-$V.fwsc"
git -C "$ROOT" checkout -- firmware.json 2>/dev/null || true   # (the copy's build wrote it again)
cp "$OUT/firmware.json" "$ROOT/firmware.json"
ls -l "$OUT"
