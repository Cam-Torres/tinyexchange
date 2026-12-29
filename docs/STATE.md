# State

Updated: 2026-12-28

## Current goal
Version 1 is built. Get it merged, then Cameron learns every part.

## Queue
1. Merge the version 1 pull request
2. Go through each part: explain it, Cameron explains it back, then makes one small change
3. Cameron rebuilds the core alone
4. Later: real Nasdaq data, then a web page and more stocks

## Last test results
2026-12-28: all 41 tests pass on the Mac, with and without memory checks. Speed: 22.6 million orders per second, up from 14.4 (see `docs/BENCHMARKS.md`).

## Known issues
- The generated orders aren't based on real market data
- Times for single orders are rough, because the Mac's clock moves in 41 ns steps

## Exact next action
Merge the version 1 pull request once its checks pass.
