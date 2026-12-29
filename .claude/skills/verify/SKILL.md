---
name: verify
description: Check that tinyexchange really works by running it like a user would, after any code change.
---

1. Build: `cmake -S . -B build && cmake --build build -j`
2. Run `./build/tinyexchange demo --no-pause` and read every step. Work out by hand which orders should trade, at what price, and what should be left. Prices listed top to bottom must go from high to low.
3. Run `./build/tinyexchange speed`. It should report 1 million orders with no warning. Compare it with `docs/BENCHMARKS.md`; the trade and cancel counts must match the last recording unless the generator changed.
4. Try a bad order file and a missing one. Both should print a clear error and exit with 1, not crash.
5. If the demo's output changed, record it again with `python3 tools/record_demo.py` and look at `docs/demo.svg` in a browser.
