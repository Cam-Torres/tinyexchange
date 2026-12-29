#include "order_book.h"

#include <algorithm>
#include <iterator>

Result OrderBook::addLimit(OrderId id, Side side, Price price, Quantity quantity) {
  if (price <= 0) return {};
  return submit(id, side, price, quantity);
}

Result OrderBook::addMarket(OrderId id, Side side, Quantity quantity) {
  return submit(id, side, std::nullopt, quantity);
}

Result OrderBook::submit(OrderId id, Side side, std::optional<Price> limit, Quantity quantity) {
  if (quantity <= 0 || locations_.contains(id)) return {};

  Result result{.accepted = true, .trades = {}};
  if (side == Side::Buy) {
    result.trades = match(asks_, id, limit, quantity);
    if (limit && quantity > 0) rest(bids_, id, side, *limit, quantity);
  } else {
    result.trades = match(bids_, id, limit, quantity);
    if (limit && quantity > 0) rest(asks_, id, side, *limit, quantity);
  }
  return result;
}

template <typename Levels>
std::vector<Trade> OrderBook::match(Levels& levels, OrderId id, std::optional<Price> limit,
                                    Quantity& quantity) {
  std::vector<Trade> trades;
  while (quantity > 0 && !levels.empty()) {
    const auto best = levels.begin();
    const Price price = best->first;
    Level& level = best->second;

    // The map's own sort order says which price is better, so this works for both sides.
    const bool pastLimit = limit && levels.key_comp()(*limit, price);
    if (pastLimit) break;

    Order& resting = level.front();
    const Quantity traded = std::min(quantity, resting.quantity);
    trades.push_back({resting.id, id, price, traded});
    quantity -= traded;
    resting.quantity -= traded;

    if (resting.quantity == 0) {
      locations_.erase(resting.id);
      level.pop_front();
      if (level.empty()) levels.erase(best);
    }
  }
  return trades;
}

template <typename Levels>
void OrderBook::rest(Levels& levels, OrderId id, Side side, Price price, Quantity quantity) {
  Level& level = levels[price];  // creates an empty level if this price is new
  level.push_back({id, quantity});
  locations_[id] = {side, price, std::prev(level.end())};
}

bool OrderBook::cancel(OrderId id) {
  const auto found = locations_.find(id);
  if (found == locations_.end()) return false;

  if (found->second.side == Side::Buy) {
    remove(bids_, found->second);
  } else {
    remove(asks_, found->second);
  }
  locations_.erase(found);
  return true;
}

template <typename Levels>
void OrderBook::remove(Levels& levels, const Location& location) {
  const auto level = levels.find(location.price);
  level->second.erase(location.order);
  if (level->second.empty()) levels.erase(level);
}

std::optional<Price> OrderBook::bestBid() const {
  if (bids_.empty()) return std::nullopt;
  return bids_.begin()->first;
}

std::optional<Price> OrderBook::bestAsk() const {
  if (asks_.empty()) return std::nullopt;
  return asks_.begin()->first;
}

Quantity OrderBook::quantityAt(Side side, Price price) const {
  const auto total = [price](const auto& levels) {
    Quantity sum = 0;
    if (const auto level = levels.find(price); level != levels.end()) {
      for (const Order& order : level->second) sum += order.quantity;
    }
    return sum;
  };
  return side == Side::Buy ? total(bids_) : total(asks_);
}

std::vector<LevelSummary> OrderBook::bestLevels(Side side, std::size_t count) const {
  const auto summarize = [count](const auto& levels) {
    std::vector<LevelSummary> summaries;
    for (const auto& [price, level] : levels) {
      if (summaries.size() == count) break;
      LevelSummary summary{price, 0, level.size()};
      for (const Order& order : level) summary.quantity += order.quantity;
      summaries.push_back(summary);
    }
    return summaries;
  };
  return side == Side::Buy ? summarize(bids_) : summarize(asks_);
}
