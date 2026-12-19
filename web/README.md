# Web demo

A playable browser build of Cubiclings at `site/play/`, for iPhone Safari and desktop browsers. It runs the same
C++ core as the app (compiled to WebAssembly) with a JavaScript port of the SwiftUI home screen, all 19 skins,
and every sheet: hire reveal, roster, payslip, work orders, job hop, skin shop with 3-minute trials, settings and
unlocks (purchases are simulated). A demo strip on top speeds time up (1×/10×/60×), skips 10 minutes and grants coins.

Rebuild after changing the core, strings or memes:

```sh
source ~/emsdk/emsdk_env.sh
web/build.sh             # core -> site/play/core.js (WASM inlined)
python3 web/gen_data.py  # strings, names, memes, roasts -> site/play/data.js
python3 web/subset_fonts.py  # pixel fonts subset to the characters used (needs fonttools + brotli)
```

Serve `site/` locally with `python3 -m http.server` and open `/play/`. Query flags: `?demo` loads a filled-in
office on first visit, `?skin=<id>` starts a trial of a skin, `?en` / `?zh` pick the language.
