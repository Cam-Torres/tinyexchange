#include "demo.h"

#include <unistd.h>

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <string>
#include <thread>

namespace {

constexpr std::size_t kLevelsShown = 3;
constexpr Quantity kSharesPerBlock = 20;
constexpr Quantity kMostBlocks = 24;

constexpr const char* kGreen = "\033[32m";
constexpr const char* kRed = "\033[31m";
constexpr const char* kBold = "\033[1m";
constexpr const char* kReset = "\033[0m";

class Screen {
 public:
  // Colors and redrawing only make sense in a terminal, not in a file.
  Screen() : terminal_(isatty(STDOUT_FILENO) == 1) {}

  void clear() const { std::printf("%s", terminal_ ? "\033[H\033[2J" : "\n"); }

  void line(const char* color, const std::string& text) const {
    std::printf("  %s%s%s\n", terminal_ ? color : "", text.c_str(), terminal_ ? kReset : "");
  }

 private:
  bool terminal_;
};

std::string padLeft(const std::string& text, std::size_t width) {
  return text.size() >= width ? text : std::string(width - text.size(), ' ') + text;
}

std::string describe(const LevelSummary& level) {
  const Quantity blocks = std::clamp<Quantity>(level.quantity / kSharesPerBlock, 1, kMostBlocks);
  return padLeft(formatPrice(level.price), 8) + padLeft(std::to_string(level.quantity), 8) + "  " +
         std::string(static_cast<std::size_t>(blocks), '#');
}

std::string describe(const Request& request) {
  const std::string id = std::to_string(request.id);
  if (request.action == Action::Cancel) return "Cancel order " + id;
  return "Order " + id + ": " + (request.side == Side::Buy ? "buy " : "sell ") +
         std::to_string(request.quantity) + " at " +
         (request.action == Action::Market ? "market" : formatPrice(request.price));
}

void drawBook(const Screen& screen, const OrderBook& book) {
  const auto sells = book.bestLevels(Side::Sell, kLevelsShown);
  const auto buys = book.bestLevels(Side::Buy, kLevelsShown);

  screen.line("", "   PRICE  SHARES");
  // Highest price on top, so the best sell price sits right above the best buy price.
  for (std::size_t i = sells.size(); i < kLevelsShown; ++i) screen.line("", "");
  for (auto level = sells.rbegin(); level != sells.rend(); ++level) {
    screen.line(kRed, describe(*level) + (level + 1 == sells.rend() ? "  sellers" : ""));
  }
  screen.line("", "  ----------------");
  for (std::size_t i = 0; i < buys.size(); ++i) {
    screen.line(kGreen, describe(buys[i]) + (i == 0 ? "  buyers" : ""));
  }
  for (std::size_t i = buys.size(); i < kLevelsShown; ++i) screen.line("", "");
}

void drawResult(const Screen& screen, const Request& request, const Result& result) {
  if (!result.accepted) {
    screen.line(kBold, request.action == Action::Cancel ? "Not found: nothing to cancel"
                                                        : "Rejected: that ID is already waiting");
    return;
  }
  if (request.action == Action::Cancel) {
    screen.line(kBold, "Canceled");
    return;
  }

  Quantity left = request.quantity;
  for (const Trade& trade : result.trades) {
    left -= trade.quantity;
    screen.line(kBold, "TRADE  " + std::to_string(trade.quantity) + " shares at " +
                           formatPrice(trade.price) + " with order " +
                           std::to_string(trade.restingId));
  }
  if (left == 0) return;
  screen.line("", std::to_string(left) + (request.action == Action::Limit
                                              ? " shares wait in the book"
                                              : " shares dropped: nobody left to trade with"));
}

}  // namespace

void playDemo(const std::vector<Step>& steps, bool pause) {
  using namespace std::chrono_literals;
  const Screen screen;
  OrderBook book;

  for (const Step& step : steps) {
    const Result result = send(book, step.request);
    screen.clear();
    screen.line(kBold, "tinyexchange: one stock, fake money");
    screen.line("", "");
    screen.line("", step.caption);
    screen.line("", "");
    drawBook(screen, book);
    screen.line("", "");
    screen.line("", "> " + describe(step.request));
    drawResult(screen, step.request, result);
    std::fflush(stdout);
    if (pause) std::this_thread::sleep_for(result.trades.empty() ? 1800ms : 4000ms);
  }
}
