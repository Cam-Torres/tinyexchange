#include "order_file.h"

#include <charconv>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string_view>

namespace {

// A whole number from 1 to a billion, which keeps every later sum far from overflowing.
std::optional<std::int64_t> readNumber(std::string_view text) {
  std::int64_t value = 0;
  const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
  if (error != std::errc() || end != text.data() + text.size()) return std::nullopt;
  if (value < 1 || value > 1'000'000'000) return std::nullopt;
  return value;
}

// "100.25" becomes 10025. It must have exactly two digits after the point.
std::optional<Price> readPrice(std::string_view text) {
  if (text.size() < 4 || text[text.size() - 3] != '.') return std::nullopt;
  std::string digits(text);
  digits.erase(digits.size() - 3, 1);
  if (digits.find_first_not_of("0123456789") != std::string::npos) return std::nullopt;
  return readNumber(digits);
}

std::optional<Request> readRequest(const std::string& line) {
  std::istringstream stream(line);
  std::vector<std::string> words;
  for (std::string word; stream >> word;) words.push_back(word);

  if (words.size() == 2 && words[0] == "cancel") {
    const auto id = readNumber(words[1]);
    if (!id) return std::nullopt;
    return Request{.action = Action::Cancel, .id = static_cast<OrderId>(*id)};
  }

  if (words.size() != 5 || words[3] != "at") return std::nullopt;
  if (words[1] != "buy" && words[1] != "sell") return std::nullopt;
  const auto id = readNumber(words[0]);
  const auto quantity = readNumber(words[2]);
  if (!id || !quantity) return std::nullopt;

  Request request{.action = Action::Market,
                  .id = static_cast<OrderId>(*id),
                  .side = words[1] == "buy" ? Side::Buy : Side::Sell,
                  .quantity = *quantity};
  if (words[4] != "market") {
    const auto price = readPrice(words[4]);
    if (!price) return std::nullopt;
    request.action = Action::Limit;
    request.price = *price;
  }
  return request;
}

}  // namespace

std::vector<Step> readOrderFile(std::istream& input) {
  std::vector<Step> steps;
  std::string caption;
  std::string line;
  for (int number = 1; std::getline(input, line); ++number) {
    if (!line.empty() && line.back() == '\r') line.pop_back();  // files saved on Windows
    const std::size_t start = line.find_first_not_of(" \t");
    if (start == std::string::npos || line[start] == '#') continue;
    if (line[start] == '>') {
      const std::size_t text = line.find_first_not_of(" \t", start + 1);
      caption = text == std::string::npos ? "" : line.substr(text);
      continue;
    }

    const auto request = readRequest(line);
    if (!request) {
      throw std::runtime_error("line " + std::to_string(number) + " isn't a valid order: " + line);
    }
    steps.push_back({caption, *request});
  }
  return steps;
}

std::string formatPrice(Price price) {
  const std::string cents = std::to_string(price % 100);
  return std::to_string(price / 100) + (cents.size() == 1 ? ".0" : ".") + cents;
}
