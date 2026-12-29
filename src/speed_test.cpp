#include "speed_test.h"

#include <algorithm>
#include <chrono>
#include <stdexcept>

namespace {

using Clock = std::chrono::steady_clock;

double nanoseconds(Clock::duration time) {
  return std::chrono::duration<double, std::nano>(time).count();
}

double smallestClockStep() {
  double smallest = 1e9;
  for (int i = 0; i < 1000; ++i) {
    const auto start = Clock::now();
    auto end = Clock::now();
    while (end == start) end = Clock::now();
    smallest = std::min(smallest, nanoseconds(end - start));
  }
  return smallest;
}

// `sorted` must be in order. A fraction of 0.99 gives the time 99% of orders beat.
double percentile(const std::vector<double>& sorted, double fraction) {
  const auto index = static_cast<std::size_t>(fraction * static_cast<double>(sorted.size()));
  return sorted[std::min(index, sorted.size() - 1)];
}

}  // namespace

SpeedReport measureSpeed(const std::vector<Request>& requests, int runs) {
  if (requests.empty() || runs < 1) throw std::invalid_argument("nothing to measure");

  SpeedReport report;
  report.orders = requests.size();

  // Count what happens, untimed. This also warms up the processor.
  {
    OrderBook book;
    for (const Request& request : requests) {
      const Result result = send(book, request);
      report.trades += result.trades.size();
      if (request.action == Action::Cancel && result.accepted) ++report.canceled;
      report.mostWaiting = std::max(report.mostWaiting, book.orderCount());
    }
  }

  // Whole runs, with the clock read only at the start and end.
  std::vector<double> speeds;
  for (int run = 0; run < runs; ++run) {
    OrderBook book;
    std::size_t trades = 0;
    const auto start = Clock::now();
    for (const Request& request : requests) trades += send(book, request).trades.size();
    const auto end = Clock::now();
    if (trades != report.trades) throw std::logic_error("two runs gave different trades");
    speeds.push_back(static_cast<double>(requests.size()) / nanoseconds(end - start) * 1e9);
  }
  std::sort(speeds.begin(), speeds.end());
  report.ordersPerSecond = speeds[speeds.size() / 2];
  report.slowestRun = speeds.front();
  report.fastestRun = speeds.back();

  // One more run that times every order by itself.
  std::vector<double> times;
  times.reserve(requests.size());
  OrderBook book;
  for (const Request& request : requests) {
    const auto start = Clock::now();
    send(book, request);
    times.push_back(nanoseconds(Clock::now() - start));
  }
  std::sort(times.begin(), times.end());
  report.typicalNs = percentile(times, 0.50);
  report.slowest1PctNs = percentile(times, 0.99);
  report.clockStepNs = smallestClockStep();
  return report;
}
