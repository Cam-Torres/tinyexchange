# tinyexchange

A mini stock exchange in C++ that matches buy and sell orders, with measured speed. Fake money only.

![Recording of the terminal demo: orders arrive one at a time, trades happen, then the speed test runs](docs/demo.svg)

**32.9 million orders per second** on one core of an M4 Pro Mac, with about 10,000 orders waiting at a time.

| | Orders per second | Slowest 1% of orders |
|---|---|---|
| First version | 14.0 million | 208 ns or more |
| Reusing memory with a pool | 21.7 million | 166 ns or more |
| Direct cancels and a roomier hash map | 32.9 million | 125 ns or more |

The orders are made up, and only the matching is timed: no network and no saving to disk. [How it was measured](docs/BENCHMARKS.md).

## What it does
- **Limit orders:** buy or sell at this price or better. Anything left over waits
- **Market orders:** buy or sell now at the best prices available
- **Cancels:** remove a waiting order
- The best price trades first. At the same price, the earliest order does

## How it works

| Piece | Job |
|---|---|
| Sorted map of prices, one for each side | The best price is always first |
| Linked list of orders at each price | Keeps the line in order, and any order can leave it without moving the others |
| Hash map from order ID to its place in line | Cancels go straight to the order. It starts with room for 65,536 |
| Memory pool | Reuses the memory of finished orders instead of asking the system each time |

## Run it
Needs macOS or Linux, Git, CMake 3.24 or newer and a C++20 compiler.

```bash
cmake -S . -B build && cmake --build build -j
./build/tinyexchange demo     # about 30 seconds
./build/tinyexchange speed    # only the speed test
ctest --test-dir build --output-on-failure
```

Edit [demo/orders.txt](demo/orders.txt) to try your own orders.

## How it's tested
- Tests for each rule, such as who trades first and what happens to leftovers
- 100,000 random orders sent to both this book and a slow, simple version. After every order, both must give the same trades and hold the same orders
- 20,000 of the speed test's own orders checked the same way, trade by trade
- For each change, GitHub runs every test twice: once with memory checks on, and once on the optimized build

## Where things are

| Path | What's there |
|---|---|
| `src/order_book.*` | The matching engine |
| `src/order_generator.*` | Made-up orders for the speed test, the same on every run |
| `src/speed_test.*` | The timing |
| `src/order_file.*`, `src/demo.*` | Reading order files and drawing the demo |
| `tests/simple_book.h` | The slow, simple version |
| `docs/DECISIONS.md` | Why things are the way they are |

## License
Free to use under the [MIT License](LICENSE).

Built by Cameron Torres with the help of Claude Code.
