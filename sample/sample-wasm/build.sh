#!/bin/sh
# Creates the demo as a single HTML file. Needs Python and Emscripten, installed in ~/emsdk, $EMSDK or the path.
# Usage: sample/sample-wasm/build.sh [output directory]
set -e
cd "$(dirname "$0")/../.."

if ! command -v em++ >/dev/null; then
    export EMSDK="${EMSDK:-$HOME/emsdk}"
    if [ ! -f "$EMSDK/emsdk_env.sh" ]; then
        echo "Emscripten not found in $EMSDK, see https://emscripten.org" >&2
        exit 1
    fi
    cd "$EMSDK"
    . ./emsdk_env.sh >/dev/null 2>&1
    cd - >/dev/null
fi

OUT=${1:-build-demo}
mkdir -p "$OUT/obj"

FLAGS="-std=c++20 -O3 -DNDEBUG -fwasm-exceptions -Iinclude"
for f in src/*.cpp src/functions/*.cpp src/operators/*.cpp src/real/*.cpp src/jit/*.cpp src/jit/wasm/*.cpp sample/sample-wasm/kernel.cpp; do
    echo "$f"
done | xargs -P 8 -I{} sh -c "em++ $FLAGS -c {} -o $OUT/obj/\$(basename {}).o"

em++ -O3 -fwasm-exceptions "$OUT"/obj/*.o -o "$OUT/worker.js" --no-entry --post-js sample/sample-wasm/worker.js \
    -sSINGLE_FILE -sENVIRONMENT=worker -sALLOW_MEMORY_GROWTH -sALLOW_TABLE_GROWTH -sSTACK_SIZE=2MB \
    -sEXPORTED_RUNTIME_METHODS=cwrap,UTF8ToString,HEAPF32

python3 - "$OUT" <<'PYTHON'
import base64, pathlib, sys
out = pathlib.Path(sys.argv[1])
page = pathlib.Path('sample/sample-wasm/page.html').read_text()
for font in ('slab', 'slab-bold', 'sans', 'sans-bold'):
    page = page.replace(f'@{font}@', base64.b64encode(pathlib.Path(f'sample/sample-wasm/fonts/{font}.woff2').read_bytes()).decode())
worker = (out / 'worker.js').read_text()
assert '</script' not in worker
(out / 'muparserx-demo.html').write_text(page.replace('@worker@', worker))
PYTHON
ls -lh "$OUT/muparserx-demo.html"
