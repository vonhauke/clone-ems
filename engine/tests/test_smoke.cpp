#include <catch2/catch_test_macros.hpp>
#include <string>
#include "monza/version.h"

TEST_CASE("engine links and reports version") {
  REQUIRE(std::string(monza::engineVersion()) == "0.1.0");
  REQUIRE(monza::kRailPositive == 12.0f);
  REQUIRE(monza::kRailNegative == -9.0f);
}
