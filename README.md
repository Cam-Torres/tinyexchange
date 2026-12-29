# tinyexchange

A mini stock exchange in C++ that matches buy and sell orders, with measured speed. Fake money only.

**Status:** in progress. The order book works and is tested. The plan is in [docs/PLAN.md](docs/PLAN.md). Speed results will appear here once they are measured.

## Build and test

Needs CMake 3.24 or newer and a C++20 compiler.

```bash
cmake -S . -B build && cmake --build build -j
ctest --test-dir build --output-on-failure
```

Built by Cameron Torres with the help of Claude Code.
