#include <cstddef>
#include <cstdio>
#include <exception>
#include <string>
#include <vector>

#include "order_generator.h"
#include "speed_test.h"

namespace {

constexpr std::size_t kSpeedTestOrders = 1'000'000;
constexpr std::uint64_t kSeed = 1;

void printSpeed() {
  const SpeedReport r = measureSpeed(generateOrders(kSpeedTestOrders, kSeed), 11);
  std::printf("%zu orders: %zu trades, %zu cancels, up to %zu orders waiting\n", r.orders,
              r.trades, r.canceled, r.mostWaiting);
  std::printf("  Speed          %.1f million orders per second, one core\n",
              r.ordersPerSecond / 1e6);
  std::printf("                 (middle of 11 runs, which ranged from %.1f to %.1f)\n",
              r.slowestRun / 1e6, r.fastestRun / 1e6);
  std::printf("  Typical order  %.0f ns\n", r.typicalNs);
  std::printf("  Slowest 1%%     %.0f ns or more\n", r.slowest1PctNs);
  std::printf("  Clock          steps of %.0f ns, so times per order are approximate\n",
              r.clockStepNs);
#ifndef NDEBUG
  std::printf("  Warning: this is not an optimized build, so these results don't count.\n");
#endif
}

}  // namespace

int main(int argc, char** argv) {
  const std::vector<std::string> args(argv + 1, argv + argc);
  try {
    if (args.size() == 1 && args[0] == "speed") {
      printSpeed();
      return 0;
    }
  } catch (const std::exception& error) {
    std::fprintf(stderr, "Error: %s\n", error.what());
    return 1;
  }
  std::fprintf(stderr, "Usage: tinyexchange speed\n");
  return 2;
}
