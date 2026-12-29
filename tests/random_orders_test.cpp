#include <gtest/gtest.h>

#include <cstdint>
#include <random>
#include <string>

#include "order_book.h"
#include "simple_book.h"

// Sends the same random orders to the real book and to the slow, simple one.
// After every order, both must report the same trades and hold the same orders.
class RandomOrders : public testing::TestWithParam<std::uint64_t> {};

TEST_P(RandomOrders, MatchTheSimpleBook) {
  std::mt19937_64 random(GetParam());
  const auto pick = [&random](std::int64_t low, std::int64_t high) {
    return low + static_cast<std::int64_t>(random() % static_cast<std::uint64_t>(high - low + 1));
  };

  OrderBook book;
  SimpleBook simple;
  int trades = 0;
  int canceled = 0;
  int rejected = 0;

  for (int step = 0; step < 5000; ++step) {
    SCOPED_TRACE("step " + std::to_string(step));

    // Few IDs and few prices, so reused IDs, long lines and trades all happen often.
    // Starting both ranges at 0 includes some invalid orders too.
    const auto id = static_cast<OrderId>(pick(1, 300));
    const Side side = pick(0, 1) == 0 ? Side::Buy : Side::Sell;
    const Quantity quantity = pick(0, 20);
    const auto action = pick(1, 10);

    if (action <= 3) {
      const bool removed = book.cancel(id);
      ASSERT_EQ(removed, simple.cancel(id));
      canceled += removed;
    } else {
      const Price price = pick(1, 50) == 1 ? 0 : pick(95, 105);
      const Result actual = action == 4 ? book.addMarket(id, side, quantity)
                                        : book.addLimit(id, side, price, quantity);
      const Result expected = action == 4 ? simple.addMarket(id, side, quantity)
                                          : simple.addLimit(id, side, price, quantity);
      ASSERT_EQ(actual.accepted, expected.accepted);
      ASSERT_EQ(actual.trades, expected.trades);
      trades += static_cast<int>(actual.trades.size());
      rejected += !actual.accepted;
    }

    ASSERT_EQ(book.orderCount(), simple.orderCount());
    ASSERT_EQ(book.bestLevels(Side::Buy, 1000), simple.levels(Side::Buy));
    ASSERT_EQ(book.bestLevels(Side::Sell, 1000), simple.levels(Side::Sell));
  }

  // Make sure the random orders really exercised the book.
  EXPECT_GT(trades, 500);
  EXPECT_GT(canceled, 100);
  EXPECT_GT(rejected, 100);
}

INSTANTIATE_TEST_SUITE_P(Seeds, RandomOrders, testing::Range<std::uint64_t>(1, 21));
