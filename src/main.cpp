#include <cstdint>
#include <cstdio>
#include <exception>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "demo.h"
#include "order_generator.h"
#include "speed_test.h"

namespace {

#ifdef NDEBUG
constexpr std::size_t kSpeedTestOrders = 1'000'000;
#else
constexpr std::size_t kSpeedTestOrders = 20'000;  // a slow build's results don't count anyway
#endif
constexpr int kSpeedTestRuns = 11;
constexpr std::uint64_t kSeed = 1;

constexpr const char* kUsage =
    "Usage:\n"
    "  tinyexchange demo [FILE] [--no-pause]   play an order file (default: demo/orders.txt)\n"
    "  tinyexchange speed                      measure how fast orders are matched\n";

void runDemo(const std::string& path, bool pause) {
  std::ifstream file(path);
  if (!file) throw std::runtime_error("can't open " + path);
  const std::vector<Step> steps = readOrderFile(file);
  if (file.bad()) throw std::runtime_error("can't read " + path);
  if (steps.empty()) throw std::runtime_error("no orders in " + path);
  playDemo(steps, pause);
}

void runSpeedTest() {
  std::printf("\n  Speed test: %zu made-up orders, one core\n", kSpeedTestOrders);
  std::fflush(stdout);
  const SpeedReport r = measureSpeed(generateOrders(kSpeedTestOrders, kSeed), kSpeedTestRuns);
  std::printf("  %.1f million orders per second\n", r.ordersPerSecond / 1e6);
  std::printf("    middle of %d runs, from %.1f to %.1f\n", kSpeedTestRuns, r.slowestRun / 1e6,
              r.fastestRun / 1e6);
  std::printf("    typical order %.0f ns, slowest 1%% take %.0f ns or more\n", r.typicalNs,
              r.slowest1PctNs);
  std::printf("    this clock moves in %.0f ns steps, so those times are rough\n", r.clockStepNs);
  std::printf("    %zu trades, %zu cancels, up to %zu orders waiting\n", r.trades, r.canceled,
              r.mostWaiting);
#ifndef NDEBUG
  std::printf("  Warning: this isn't an optimized build, so these results don't count.\n");
#endif
}

}  // namespace

int main(int argc, char** argv) {
  std::vector<std::string> args(argv + 1, argv + argc);
  const bool pause = std::erase(args, "--no-pause") == 0;
  try {
    if (args.size() == 1 && args[0] == "speed") {
      runSpeedTest();
      return 0;
    }
    if (!args.empty() && args.size() <= 2 && args[0] == "demo") {
      runDemo(args.size() == 2 ? args[1] : "demo/orders.txt", pause);
      runSpeedTest();
      return 0;
    }
  } catch (const std::exception& error) {
    std::fprintf(stderr, "Error: %s\n", error.what());
    return 1;
  }
  std::fprintf(stderr, "%s", kUsage);
  return 2;
}
