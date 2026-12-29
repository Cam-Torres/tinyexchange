#pragma once

#include "order_book.h"

enum class Action { Limit, Market, Cancel };

// One line of input to the exchange. A cancel only uses `id`; a market order has no price.
struct Request {
  Action action;
  OrderId id;
  Side side = Side::Buy;
  Price price = 0;
  Quantity quantity = 0;

  bool operator==(const Request&) const = default;
};

inline Result send(OrderBook& book, const Request& request) {
  switch (request.action) {
    case Action::Limit:
      return book.addLimit(request.id, request.side, request.price, request.quantity);
    case Action::Market:
      return book.addMarket(request.id, request.side, request.quantity);
    case Action::Cancel:
      return {.accepted = book.cancel(request.id), .trades = {}};
  }
  return {};
}
