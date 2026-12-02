#!/usr/bin/env bash
# Host-check build. NOT the OpenOrbis toolchain, NOT a PS4 build.
# See README.md in this directory for exactly what this does and doesn't prove.
set -euo pipefail
cd "$(dirname "$0")/../.."   # repo root

OUT_DIR=build/hostcheck
mkdir -p "$OUT_DIR"

echo "== Regenerating bitmap font header =="
python3 tools/gen_font.py

echo "== Compiling host-check binary (g++, mock PS4 headers) =="
g++ -std=c++17 -O1 -Wall -Wextra \
  -o "$OUT_DIR/chlome_hostcheck" \
  src/main.cpp

echo "== Running package metadata / GP4 structure test =="
python3 tools/hostcheck/test_packaging.py

echo "== Running HTML/link extractor unit test (no network needed) =="
g++ -std=c++17 -O1 -Wall -Wextra \
  -o "$OUT_DIR/test_html_extract" \
  tools/hostcheck/test_html_extract.cpp
"$OUT_DIR/test_html_extract"

echo "== Running persistence (Store) unit test =="
g++ -std=c++17 -O1 -Wall -Wextra \
  -o "$OUT_DIR/test_store" \
  tools/hostcheck/test_store.cpp
rm -rf /tmp/chlome_store_test /tmp/chlome_store_test_does_not_exist
"$OUT_DIR/test_store"

echo "== Running scripted UI smoke test (view cycling + address bar + keyboard) =="
CHLOME_DATA_DIR="$OUT_DIR/data" "$OUT_DIR/chlome_hostcheck" \
  --script tools/hostcheck/demo_script.txt \
  --frames 100 \
  --dump-ppm "$OUT_DIR/frame.ppm"

echo "== Running scripted UI smoke test (history/list view screenshot) =="
CHLOME_DATA_DIR="$OUT_DIR/data" "$OUT_DIR/chlome_hostcheck" \
  --script tools/hostcheck/demo_script_history.txt \
  --frames 10 \
  --dump-ppm "$OUT_DIR/frame_history.ppm"

echo "== Converting .ppm -> .png (if Pillow is available) =="
python3 - "$OUT_DIR/frame.ppm" "$OUT_DIR/frame.png" "$OUT_DIR/frame_history.ppm" "$OUT_DIR/frame_history.png" <<'PY'
import sys
try:
    from PIL import Image
    for i in range(0, len(sys.argv) - 1, 2):
        Image.open(sys.argv[1 + i]).save(sys.argv[2 + i])
        print("wrote", sys.argv[2 + i])
except Exception as e:
    print("PNG conversion skipped:", e)
PY

echo "== Host-check data directory contents (persistence check) =="
ls -la "$OUT_DIR/data" || true

echo "Host-check complete. See $OUT_DIR/frame.png (or .ppm) for a screenshot"
echo "of the rendered UI after the scripted input sequence."
