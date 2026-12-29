#pragma once

#include <cstddef>
#include <vector>

#include "request.h"

struct SpeedReport {
  std::size_t orders = 0;
  std::size_t trades = 0;
  std::size_t canceled = 0;
  std::size_t mostWaiting = 0;  // the most orders in the book at once

  double ordersPerSecond = 0;  // median of several runs
  double slowestRun = 0;
  double fastestRun = 0;

  // Nanoseconds for one order, including about one clock reading each.
  double typicalNs = 0;      // half of orders are faster than this
  double slowest1PctNs = 0;  // 99 in 100 orders are faster than this
  double clockStepNs = 0;    // the smallest time the clock can tell apart
};

// Runs everything on one thread. The orders are made beforehand, so only the book is timed.
SpeedReport measureSpeed(const std::vector<Request>& requests, int runs);
