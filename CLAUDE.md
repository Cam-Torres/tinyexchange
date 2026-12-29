# tinyexchange

A mini stock exchange that matches buy and sell orders, with measured speed. A portfolio project by Cameron Torres. Fake money only.

## Stack
- C++20, built with CMake
- GoogleTest for tests (CMake downloads it into the build folder)
- No other libraries. Everything must be free to build and run

## Hard rules
- No secrets in git
- Ask before anything destructive and before installing anything
- One feature branch per task; never force-push; never commit straight to main
- Speed numbers must be measured, never guessed. Say which machine and build made them
- Prices are whole cents, never decimals
- Keep the code simple enough for Cameron to explain every part

## Commands
- Build: `cmake -S . -B build && cmake --build build -j`
- Test: `ctest --test-dir build --output-on-failure`
- Test with memory checks: `cmake -S . -B build-sanitize -DSANITIZE=ON -DCMAKE_BUILD_TYPE=Debug && cmake --build build-sanitize -j && ctest --test-dir build-sanitize --output-on-failure`
- Demo: `./build/tinyexchange demo` (add `--no-pause` to skip the waits)
- Speed test: `./build/tinyexchange speed`
- Record the demo again: `python3 tools/record_demo.py`

## Self-check
Before calling a change done, run the program and use the changed part like a user would (`/verify`), fix what's broken, then report what was checked. Tests passing is not enough. Docs-only changes can skip this.

## Pointers
- `docs/PLAN.md`: what version 1 includes and what gets cut first
- `docs/STATE.md`: current state
- `docs/BENCHMARKS.md`: speed results and how they were measured
- `docs/DECISIONS.md`: why things are the way they are
- `PRODUCT.md`: who it's for and what matters
- `docs/SECURITY.md`: what to protect
