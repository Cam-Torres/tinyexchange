#pragma once

#include <algorithm>
#include <map>
#include <optional>
#include <vector>

#include "order_book.h"

// The same rules as OrderBook, written in the most obvious way: one plain list,
// searched from start to end every time. Far too slow to use, but easy to trust.
class SimpleBook {
 public:
  Result addLimit(OrderId id, Side side, Price price, Quantity quantity) {
    if (price <= 0) return {};
    return submit(id, side, price, quantity);
  }

  Result addMarket(OrderId id, Side side, Quantity quantity) {
    return submit(id, side, std::nullopt, quantity);
  }

  bool cancel(OrderId id) {
    return std::erase_if(orders_, [id](const Order& order) { return order.id == id; }) > 0;
  }

  std::size_t orderCount() const { return orders_.size(); }

  std::vector<LevelSummary> levels(Side side) const {
    std::map<Price, LevelSummary> byPrice;
    for (const Order& order : orders_) {
      if (order.side != side) continue;
      LevelSummary& level = byPrice[order.price];
      level.price = order.price;
      level.quantity += order.quantity;
      level.orders += 1;
    }
    std::vector<LevelSummary> result;
    for (const auto& [price, level] : byPrice) result.push_back(level);
    if (side == Side::Buy) std::reverse(result.begin(), result.end());
    return result;
  }

 private:
  struct Order {
    OrderId id;
    Side side;
    Price price;
    Quantity quantity;
  };

  Result submit(OrderId id, Side side, std::optional<Price> limit, Quantity quantity) {
    if (quantity <= 0) return {};
    for (const Order& order : orders_) {
      if (order.id == id) return {};
    }

    Result result{.accepted = true, .trades = {}};
    while (quantity > 0) {
      const auto best = findBest(side, limit);
      if (best == orders_.end()) break;
      const Quantity traded = std::min(quantity, best->quantity);
      result.trades.push_back({best->id, id, best->price, traded});
      quantity -= traded;
      best->quantity -= traded;
      if (best->quantity == 0) orders_.erase(best);
    }
    if (limit && quantity > 0) orders_.push_back({id, side, *limit, quantity});
    return result;
  }

  // The best order on the other side. Orders are stored in arrival order, so only
  // replacing the choice when a price is strictly better keeps the earliest one.
  std::vector<Order>::iterator findBest(Side incoming, std::optional<Price> limit) {
    auto best = orders_.end();
    for (auto order = orders_.begin(); order != orders_.end(); ++order) {
      if (order->side == incoming) continue;
      const bool buying = incoming == Side::Buy;
      if (limit && (buying ? order->price > *limit : order->price < *limit)) continue;
      if (best == orders_.end() ||
          (buying ? order->price < best->price : order->price > best->price)) {
        best = order;
      }
    }
    return best;
  }

  std::vector<Order> orders_;
};
