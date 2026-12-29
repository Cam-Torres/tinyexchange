# Decisions

Append-only: add new lines, never change old ones. Format: `YYYY-MM-DD — decision — why`

2026-12-28 — C++20, CMake and GoogleTest — C++ is a core language at trading firms, and these are its common free tools
2026-12-28 — One stock with limit orders, market orders and cancels — the core of a real exchange, and small enough to explain fully
2026-12-28 — Sorted map of prices, linked list per price, hash map by order ID — simple first, so a faster version can be measured against it
2026-12-28 — Generated orders before real Nasdaq data — repeatable runs make speed tests fair, and Nasdaq's sample files are several gigabytes
2026-12-28 — Terminal demo, no website in version 1 — the matching engine and its speed are the point
2026-12-28 — A memory pool is the first speed improvement — a profile showed memory requests taking much of the time, and it only changed a few lines
2026-12-28 — The generator only cancels orders that are still waiting, and keeps about 10,000 waiting — cancels that find nothing are almost free and made the speed look better than it was
2026-12-28 — Record the demo as an animated SVG with a small Python script — it shows the real output, stays sharp, and needs nothing installed
2026-12-28 — Build all of version 1 in one branch — Cameron chose to finish the project first and learn it afterward
2026-12-28 — Each waiting order remembers its price level, and the hash map starts with room for 65,536 orders — both were measured and changed only a few lines
2026-12-28 — Make a new trade list for each order, though reusing one is faster — reuse would leave old results pointing at new data
