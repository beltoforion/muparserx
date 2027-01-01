# Live demo

Shows a formula as a surface made of up to several million points. Every point is one evaluation by muparserx, which runs in the browser as WebAssembly. The three engines can be compared: general engine, precompiled formulas and machine code.

Create the demo as a single HTML file with [Emscripten](https://emscripten.org) and Python:

```
sample/sample-wasm/build.sh
```

The script looks for Emscripten in the path, in `$EMSDK` and in `~/emsdk`.

Open `build-demo/muparserx-demo.html` in a browser.

| File | |
|---|---|
| `kernel.cpp` | Connects muparserx with the page |
| `JitWasm.h` | Just-in-time compiler for WebAssembly, an implementation of `IJit` |
| `worker.js` | Runs the calculation in several threads |
| `page.html` | User interface and graphics |

The fonts are subsets of Open Sans and Roboto Slab by Google, distributed under the [Apache License 2.0](fonts/LICENSE).
