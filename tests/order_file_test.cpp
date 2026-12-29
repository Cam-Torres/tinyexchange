#include "order_file.h"

#include <gtest/gtest.h>

#include <sstream>
#include <stdexcept>
#include <string>

static std::vector<Step> read(const std::string& text) {
  std::istringstream input(text);
  return readOrderFile(input);
}

TEST(OrderFile, ReadsEveryKindOfLine) {
  const auto steps = read(
      "# ignored\n\n> Hello\n1 buy 10 at 100.05\r\n  2 sell 20 at market\n> Bye\ncancel 1");
  ASSERT_EQ(steps.size(), 3u);
  EXPECT_EQ(steps[0].caption, "Hello");
  EXPECT_EQ(steps[0].request, (Request{Action::Limit, 1, Side::Buy, 10005, 10}));
  EXPECT_EQ(steps[1].caption, "Hello");
  EXPECT_EQ(steps[1].request, (Request{Action::Market, 2, Side::Sell, 0, 20}));
  EXPECT_EQ(steps[2].caption, "Bye");
  EXPECT_EQ(steps[2].request, (Request{Action::Cancel, 1}));
}

TEST(OrderFile, RejectsBadLines) {
  for (const char* line :
       {"hello", "cancel", "cancel x", "1 hold 10 at 100.00", "1 buy 10 for 100.00",
        "1 buy 0 at 100.00", "1 buy -5 at 100.00", "1 buy 10 at 100", "1 buy 10 at 100.5",
        "1 buy 10 at 1e2.00", "1 buy 10 at 0.00", "1 buy 10 at -1.00", "1 buy 10 at 100.00 now",
        "1 buy 99999999999999999999 at 100.00", "1 buy 10 at 99999999999999999999.00"}) {
    EXPECT_THROW(read(line), std::runtime_error) << line;
  }
}

TEST(OrderFile, ErrorsNameTheLine) {
  try {
    read("1 buy 10 at 100.00\n\noops");
    FAIL() << "should have thrown";
  } catch (const std::runtime_error& error) {
    EXPECT_NE(std::string(error.what()).find("line 3"), std::string::npos);
  }
}

TEST(FormatPrice, AlwaysShowsTwoDecimals) {
  EXPECT_EQ(formatPrice(10025), "100.25");
  EXPECT_EQ(formatPrice(10005), "100.05");
  EXPECT_EQ(formatPrice(7), "0.07");
}
