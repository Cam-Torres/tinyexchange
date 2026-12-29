# Speed results

Measured 2026-12-28 on a MacBook with an M4 Pro, on battery, with Apple clang 21 and CMake's Release build. One thread.

| Version | Commit | Orders per second | Typical order | Slowest 1% |
|---|---|---|---|---|
| First version | `98389f6` | 14.4 million | 42 ns | 208 ns or more |
| With a memory pool | `268812a` | 22.6 million | 42 ns | 166 ns or more |

Each speed is the middle of five results. The two versions took turns, so anything else the Mac was doing affected both. The five results ranged from 14.3 to 14.6 million, and from 22.3 to 22.6 million.

## What one result is
- 1 million orders are made before the timer starts. Every run uses the same ones
- They run through an empty book 11 times, and the middle speed counts
- One more run times each order by itself, for the typical and slowest 1% times

## What changed
A profile of the first version showed much of the time going to asking the system for memory and giving it back, once or more per order. The memory pool (`std::pmr::unsynchronized_pool_resource`) gets memory in big blocks and reuses the pieces.

## What to know about these numbers
- **The orders are made up.** They were built to have many cancels (63% of limit orders) and about 10,000 orders waiting. The exact mix is a choice, not copied from a real market
- **Times for single orders are rough.** This Mac's clock moves in 41 ns steps, so 42 ns means "about one step". They also include reading the clock
- **Only the matching is timed.** A real exchange also handles a network, saved records and many stocks

## An early mistake
The first order generator often canceled orders that had already traded. Those cancels do almost nothing, so the speed looked better than it was (17.7 million for the first version). The generator now only cancels orders that are still waiting, and a test checks that.

## Measure it yourself
```bash
cmake -S . -B build && cmake --build build -j
./build/tinyexchange speed
```
