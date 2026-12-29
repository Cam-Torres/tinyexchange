#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <list>
#include <map>
#include <memory_resource>
#include <optional>
#include <unordered_map>
#include <vector>

using OrderId = std::uint64_t;
using Price = std::int64_t;  // whole cents, so $100.25 is 10025
using Quantity = std::int64_t;

enum class Side { Buy, Sell };

struct Trade {
  OrderId restingId;   // the order that was already waiting
  OrderId incomingId;  // the order that just arrived
  Price price;         // always the waiting order's price
  Quantity quantity;

  bool operator==(const Trade&) const = default;
};

struct Result {
  bool accepted = false;  // false if the order was invalid and changed nothing
  std::vector<Trade> trades;
};

// Everything waiting at one price.
struct LevelSummary {
  Price price;
  Quantity quantity;
  std::size_t orders;

  bool operator==(const LevelSummary&) const = default;
};

// All waiting orders for one stock.
// Rule: the best price trades first. At the same price, the earliest order does.
class OrderBook {
 public:
  OrderBook() { locations_.reserve(kExpectedOrders); }

  // Trades at `price` or better. Anything left over waits in the book.
  // Rejected if the price or quantity isn't positive, or the ID is already waiting.
  Result addLimit(OrderId id, Side side, Price price, Quantity quantity);

  // Trades now at the best prices available. Anything left over is dropped.
  Result addMarket(OrderId id, Side side, Quantity quantity);

  // Removes a waiting order. Returns false if no order with that ID is waiting.
  bool cancel(OrderId id);

  std::optional<Price> bestBid() const;  // highest price a buyer will pay
  std::optional<Price> bestAsk() const;  // lowest price a seller will take
  Quantity quantityAt(Side side, Price price) const;
  std::vector<LevelSummary> bestLevels(Side side, std::size_t count) const;  // best price first
  std::size_t orderCount() const { return locations_.size(); }

 private:
  // Room set aside for waiting orders. More still fit, but the hash map then has to grow,
  // which makes one unlucky order slow. A power of two makes its lookups a little cheaper.
  static constexpr std::size_t kExpectedOrders = 65536;

  struct Order {
    OrderId id;
    Quantity quantity;
  };
  using Level = std::pmr::list<Order>;  // orders at one price, earliest first

  // Where a waiting order is, so cancel doesn't have to search for it.
  // Maps and lists never move their items, so these stay valid until the order is gone.
  struct Location {
    Side side;
    Price price;
    Level* level;
    Level::iterator order;
  };

  // Sorted so that begin() is always the best price.
  using Bids = std::pmr::map<Price, Level, std::greater<Price>>;
  using Asks = std::pmr::map<Price, Level, std::less<Price>>;

  // An empty limit means any price is fine (a market order).
  Result submit(OrderId id, Side side, std::optional<Price> limit, Quantity quantity);

  // Trades against `levels` until `quantity` runs out or the best price is past the limit.
  // Lowers `quantity` to whatever is left.
  template <typename Levels>
  std::vector<Trade> match(Levels& levels, OrderId id, std::optional<Price> limit,
                           Quantity& quantity);

  template <typename Levels>
  void rest(Levels& levels, OrderId id, Side side, Price price, Quantity quantity);

  template <typename Levels>
  void remove(Levels& levels, const Location& location);

  // Every order needs a little memory, and asking the system for it each time was slow.
  // The pool gets it in big blocks and reuses the pieces of finished orders.
  // It must come first: members are destroyed in reverse order, and the rest use it.
  std::pmr::unsynchronized_pool_resource memory_;

  Bids bids_{&memory_};
  Asks asks_{&memory_};
  std::pmr::unordered_map<OrderId, Location> locations_{&memory_};
};
