# Speed results

Measured 2026-12-28 on a MacBook with an M4 Pro, on battery, with Apple clang 21 and CMake's Release build. One thread.

| Version | Commit | Orders per second | Typical order | Slowest 1% |
|---|---|---|---|---|
| First version | `98389f6` | 14.0 million | 42 ns | 208 ns or more |
| Memory pool | `268812a` | 21.7 million | 42 ns | 166 ns or more |
| Direct cancels and a roomier hash map | `5949183` | 32.9 million | 41 ns | 125 ns or more |

Each speed is the middle of five results. The three versions took turns, so anything else the Mac was doing affected them all. The results ranged from 13.8 to 14.1, 21.7 to 21.9, and 32.7 to 33.5 million.

## What one result is
- 1 million orders are made before the timer starts. Every run uses the same ones
- They run through an empty book 11 times, and the middle speed counts
- One more run times each order by itself, for the typical and slowest 1% times

## What changed
1. **Memory pool.** A profile of the first version showed much of the time going to asking the system for memory and giving it back, once or more per order. The pool (`std::pmr::unsynchronized_pool_resource`) gets memory in big blocks and reuses the pieces.
2. **Direct cancels.** Each waiting order now remembers its price level, so a cancel no longer looks the price up in the sorted map. Alone, this went from about 22.5 to 25.7 million.
3. **A roomier hash map.** It starts with space for 65,536 orders, so it rarely has two orders in one slot and doesn't stop to grow. This went from about 25.7 to 33.9 million in the same test. Scattered order IDs gave nearly the same speed, so it doesn't depend on IDs being in order. The cost is about half a megabyte per book.

## Tried and left out
Reusing one list for the trades, instead of making a new one for each order, was about 15% faster on top of direct cancels. It would make each result stop being valid as soon as the next order arrives, which is an easy way to cause bugs.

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
