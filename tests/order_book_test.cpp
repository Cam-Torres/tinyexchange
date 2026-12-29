#include "order_book.h"

#include <gtest/gtest.h>

#include <vector>

using Trades = std::vector<Trade>;

TEST(Limit, WaitsWhenNothingMatches) {
  OrderBook book;
  EXPECT_TRUE(book.addLimit(1, Side::Buy, 9900, 10).trades.empty());
  EXPECT_TRUE(book.addLimit(2, Side::Sell, 10100, 5).trades.empty());
  EXPECT_EQ(book.bestBid(), 9900);
  EXPECT_EQ(book.bestAsk(), 10100);
  EXPECT_EQ(book.orderCount(), 2u);
}

TEST(Limit, TradesAtTheWaitingOrdersPrice) {
  OrderBook book;
  book.addLimit(1, Side::Sell, 10000, 10);
  EXPECT_EQ(book.addLimit(2, Side::Buy, 10500, 10).trades, (Trades{{1, 2, 10000, 10}}));
  EXPECT_EQ(book.orderCount(), 0u);
}

TEST(Limit, BuyTakesTheLowestSellPriceFirst) {
  OrderBook book;
  book.addLimit(1, Side::Sell, 10200, 5);
  book.addLimit(2, Side::Sell, 10000, 5);
  book.addLimit(3, Side::Sell, 10100, 5);
  EXPECT_EQ(book.addLimit(4, Side::Buy, 10200, 15).trades,
            (Trades{{2, 4, 10000, 5}, {3, 4, 10100, 5}, {1, 4, 10200, 5}}));
}

TEST(Limit, SellTakesTheHighestBuyPriceFirst) {
  OrderBook book;
  book.addLimit(1, Side::Buy, 9800, 5);
  book.addLimit(2, Side::Buy, 10000, 5);
  book.addLimit(3, Side::Buy, 9900, 5);
  EXPECT_EQ(book.addLimit(4, Side::Sell, 9800, 15).trades,
            (Trades{{2, 4, 10000, 5}, {3, 4, 9900, 5}, {1, 4, 9800, 5}}));
}

TEST(Limit, EarliestOrderTradesFirstAtTheSamePrice) {
  OrderBook book;
  book.addLimit(1, Side::Sell, 10000, 5);
  book.addLimit(2, Side::Sell, 10000, 5);
  EXPECT_EQ(book.addLimit(3, Side::Buy, 10000, 7).trades,
            (Trades{{1, 3, 10000, 5}, {2, 3, 10000, 2}}));
  EXPECT_EQ(book.quantityAt(Side::Sell, 10000), 3);
}

TEST(Limit, PartlyFilledOrderKeepsItsPlaceInLine) {
  OrderBook book;
  book.addLimit(1, Side::Sell, 10000, 10);
  book.addLimit(2, Side::Sell, 10000, 10);
  book.addLimit(3, Side::Buy, 10000, 4);
  EXPECT_EQ(book.addLimit(4, Side::Buy, 10000, 6).trades, (Trades{{1, 4, 10000, 6}}));
}

TEST(Limit, LeftoverWaitsAndStopsAtItsLimit) {
  OrderBook book;
  book.addLimit(1, Side::Sell, 10000, 5);
  book.addLimit(2, Side::Sell, 10100, 5);
  EXPECT_EQ(book.addLimit(3, Side::Buy, 10000, 8).trades, (Trades{{1, 3, 10000, 5}}));
  EXPECT_EQ(book.bestBid(), 10000);
  EXPECT_EQ(book.quantityAt(Side::Buy, 10000), 3);
  EXPECT_EQ(book.bestAsk(), 10100);
}

TEST(Market, TakesTheBestPricesAndDropsTheRest) {
  OrderBook book;
  book.addLimit(1, Side::Sell, 10000, 5);
  book.addLimit(2, Side::Sell, 99900, 5);
  EXPECT_EQ(book.addMarket(3, Side::Buy, 20).trades,
            (Trades{{1, 3, 10000, 5}, {2, 3, 99900, 5}}));
  EXPECT_EQ(book.orderCount(), 0u);
  EXPECT_FALSE(book.bestBid().has_value());
}

TEST(Market, OnAnEmptyBookDoesNothing) {
  OrderBook book;
  const Result result = book.addMarket(1, Side::Sell, 5);
  EXPECT_TRUE(result.accepted);
  EXPECT_TRUE(result.trades.empty());
  EXPECT_EQ(book.orderCount(), 0u);
}

TEST(Cancel, RemovesOnlyThatOrder) {
  OrderBook book;
  book.addLimit(1, Side::Buy, 10000, 5);
  book.addLimit(2, Side::Buy, 10000, 6);
  book.addLimit(3, Side::Buy, 10000, 7);
  EXPECT_TRUE(book.cancel(2));
  EXPECT_EQ(book.addMarket(4, Side::Sell, 12).trades,
            (Trades{{1, 4, 10000, 5}, {3, 4, 10000, 7}}));
}

TEST(Cancel, LastOrderAtAPriceUpdatesTheBestPrice) {
  OrderBook book;
  book.addLimit(1, Side::Sell, 10000, 5);
  book.addLimit(2, Side::Sell, 10100, 5);
  EXPECT_TRUE(book.cancel(1));
  EXPECT_EQ(book.bestAsk(), 10100);
}

TEST(Cancel, FailsForUnknownFilledOrCanceledOrders) {
  OrderBook book;
  EXPECT_FALSE(book.cancel(99));
  book.addLimit(1, Side::Buy, 10000, 5);
  book.addMarket(2, Side::Sell, 5);
  EXPECT_FALSE(book.cancel(1));
  book.addLimit(3, Side::Buy, 10000, 5);
  EXPECT_TRUE(book.cancel(3));
  EXPECT_FALSE(book.cancel(3));
}

TEST(Rejected, BadOrdersChangeNothing) {
  OrderBook book;
  book.addLimit(1, Side::Buy, 10000, 5);
  EXPECT_FALSE(book.addLimit(2, Side::Buy, 0, 5).accepted);
  EXPECT_FALSE(book.addLimit(2, Side::Buy, -100, 5).accepted);
  EXPECT_FALSE(book.addLimit(2, Side::Buy, 10000, 0).accepted);
  EXPECT_FALSE(book.addMarket(2, Side::Sell, -5).accepted);
  EXPECT_FALSE(book.addLimit(1, Side::Sell, 10000, 5).accepted);  // ID 1 is already waiting
  EXPECT_EQ(book.orderCount(), 1u);
  EXPECT_EQ(book.quantityAt(Side::Buy, 10000), 5);
}

TEST(Levels, AreListedBestPriceFirst) {
  OrderBook book;
  book.addLimit(1, Side::Sell, 10200, 5);
  book.addLimit(2, Side::Sell, 10000, 6);
  book.addLimit(3, Side::Sell, 10000, 7);
  book.addLimit(4, Side::Sell, 10100, 8);
  EXPECT_EQ(book.bestLevels(Side::Sell, 2),
            (std::vector<LevelSummary>{{10000, 13, 2}, {10100, 8, 1}}));
  EXPECT_TRUE(book.bestLevels(Side::Buy, 2).empty());
}

TEST(Book, KeepsWorkingPastTheRoomSetAside) {
  OrderBook book;
  const OrderId count = 100000;
  for (OrderId id = 1; id <= count; ++id) {
    ASSERT_TRUE(book.addLimit(id, Side::Buy, 9000 + static_cast<Price>(id % 100), 1).accepted);
  }
  EXPECT_EQ(book.orderCount(), count);
  for (OrderId id = 1; id <= count; ++id) ASSERT_TRUE(book.cancel(id));
  EXPECT_EQ(book.orderCount(), 0u);
  EXPECT_FALSE(book.bestBid().has_value());
}
