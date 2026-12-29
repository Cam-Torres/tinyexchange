#pragma once

#include <istream>
#include <string>
#include <vector>

#include "request.h"

struct Step {
  std::string caption;
  Request request;
};

// Reads the format explained at the top of demo/orders.txt.
// Throws std::runtime_error naming the line if one can't be read.
std::vector<Step> readOrderFile(std::istream& input);

std::string formatPrice(Price price);  // 10025 becomes "100.25"
