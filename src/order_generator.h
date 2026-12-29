#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "request.h"

// Makes up a stream of orders. The same count and seed always give the same orders,
// on any computer, so two speed tests can be compared fairly.
std::vector<Request> generateOrders(std::size_t count, std::uint64_t seed);
