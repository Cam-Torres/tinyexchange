#include "order_generator.h"

#include <algorithm>
#include <random>

namespace {

// These numbers are choices, not measurements of a real market. Two things are meant to be
// realistic: most limit orders get canceled, and many orders are waiting at once.
// Cancels are rarer while the book is filling up, then common enough to stop it growing.
constexpr std::size_t kTargetWaiting = 10000;
constexpr std::uint64_t kCancelPercentBelowTarget = 30;
constexpr std::uint64_t kCancelPercentAboveTarget = 55;
constexpr std::uint64_t kMarketPercent = 3;

constexpr Price kStartPrice = 10000;  // $100.00
constexpr Price kMaxDrift = 500;      // the price stays within $5.00 of the start

}  // namespace

std::vector<Request> generateOrders(std::size_t count, std::uint64_t seed) {
  // The standard fixes this generator's exact numbers, but not those of helpers like
  // uniform_int_distribution. Using % keeps the orders the same with every compiler.
  std::mt19937_64 random(seed);
  const auto below = [&random](std::uint64_t limit) { return random() % limit; };

  std::vector<Request> requests;
  requests.reserve(count);
  OrderBook book;             // follows along, so cancels are for orders still waiting
  std::vector<OrderId> open;  // limit orders sent and not canceled; some may have traded
  Price middle = kStartPrice;

  for (OrderId id = 1; requests.size() < count; ++id) {
    // The price wanders by a cent now and then.
    if (below(200) == 0) {
      middle += below(2) == 0 ? 1 : -1;
      middle = std::clamp(middle, kStartPrice - kMaxDrift, kStartPrice + kMaxDrift);
    }

    const std::uint64_t roll = below(100);
    const std::uint64_t cancelPercent = book.orderCount() < kTargetWaiting
                                            ? kCancelPercentBelowTarget
                                            : kCancelPercentAboveTarget;
    if (roll < cancelPercent && book.orderCount() > 0) {
      // Pick random orders until one is still waiting.
      OrderId picked = 0;
      do {
        const std::size_t index = below(open.size());
        picked = open[index];
        open[index] = open.back();
        open.pop_back();
      } while (!book.cancel(picked));
      requests.push_back({.action = Action::Cancel, .id = picked});
      continue;
    }

    const Side side = below(2) == 0 ? Side::Buy : Side::Sell;
    const auto quantity = static_cast<Quantity>(1 + below(500));
    if (roll < cancelPercent + kMarketPercent) {
      requests.push_back({Action::Market, id, side, 0, quantity});
      send(book, requests.back());
      continue;
    }

    // Most orders wait near the middle price, with fewer further away.
    // 1 in 20 offers a better price than the middle, so it usually trades right away.
    Price distance = 1;
    while (distance < 100 && below(10) != 0) ++distance;
    if (below(20) == 0) distance = -distance;
    const Price price = side == Side::Buy ? middle - distance : middle + distance;
    requests.push_back({Action::Limit, id, side, price, quantity});
    send(book, requests.back());
    open.push_back(id);
  }
  return requests;
}
