#!/bin/sh
# Bebux: build with fm1-base's tools.
#   ./build.sh            the firmware package (app/build/*.fwsc), needs JieLi's toolchain:
#                         base/tools/setup_toolchain.sh --only jieli,ac79-sdk
#   ./build.sh --host     the simulator (app/build/host/bebux_host), only needs cc and python3 with Pillow
set -e
cd "$(dirname "$0")"
PY="${PYTHON:-python3}"
[ -x base/.venv/bin/python ] && PY=base/.venv/bin/python
if [ "$1" = "--host" ]; then exec "$PY" base/tools/build.py app --host; fi
exec "$PY" base/tools/build.py app --no-ble "$@"
