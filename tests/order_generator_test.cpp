#include "order_generator.h"

#include <gtest/gtest.h>

#include "speed_test.h"

TEST(Generator, SameSeedGivesTheSameOrders) {
  EXPECT_EQ(generateOrders(10000, 1), generateOrders(10000, 1));
  EXPECT_NE(generateOrders(10000, 1), generateOrders(10000, 2));
}

TEST(Generator, MakesABusyBookWithManyCancels) {
  const auto requests = generateOrders(100000, 1);
  ASSERT_EQ(requests.size(), 100000u);
  const SpeedReport report = measureSpeed(requests, 1);
  EXPECT_GT(report.canceled, 30000u);
  EXPECT_GT(report.trades, 5000u);
  EXPECT_GT(report.mostWaiting, 5000u);
  EXPECT_LT(report.mostWaiting, 15000u);
}

TEST(Generator, EveryRequestIsAccepted) {
  OrderBook book;
  for (const Request& request : generateOrders(100000, 3)) {
    ASSERT_TRUE(send(book, request).accepted);
  }
}
