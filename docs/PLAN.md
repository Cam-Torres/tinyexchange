# Plan

Agreed 2026-12-28.

## Version 1 (by 2026-12-30, done 2026-12-28)
- One made-up stock
- Limit orders, market orders and cancels
- Best price trades first, then the earliest order. An order can be partly filled
- Data structures: a sorted map of prices, a linked list of orders at each price, and a hash map to find an order by its ID
- An order generator that makes the same orders on every run, with many cancels, plus a small demo file that can be edited by hand
- A terminal demo of about 30 seconds
- A speed test: orders per second, typical time per order, and the slowest 1%. Goal: at least 1 million orders per second on one core
- Thousands of random orders checked against a slow, simple version
- The recording and measured results at the top of the README

## Next (by 2027-01-03)
- One speed improvement, measured before and after (done, with two more)

## If time runs short
Cut the live display first, then market orders. Never cut tests, cancels or speed measurement.

## Later
1. Real Nasdaq data
2. A web page
3. More stocks
