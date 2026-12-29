# Decisions

Append-only: add new lines, never change old ones. Format: `YYYY-MM-DD — decision — why`

2026-12-28 — C++20, CMake and GoogleTest — C++ is a core language at trading firms, and these are its common free tools
2026-12-28 — One stock with limit orders, market orders and cancels — the core of a real exchange, and small enough to explain fully
2026-12-28 — Sorted map of prices, linked list per price, hash map by order ID — simple first, so a faster version can be measured against it
2026-12-28 — Generated orders before real Nasdaq data — repeatable runs make speed tests fair, and Nasdaq's sample files are several gigabytes
2026-12-28 — Terminal demo, no website in version 1 — the matching engine and its speed are the point
