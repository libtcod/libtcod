#include <libtcod/mersenne.h>

#include <catch2/catch_all.hpp>

TEST_CASE("Inverse Gaussian distributions accept bounds in either order") {
  const auto distribution = GENERATE(TCOD_DISTRIBUTION_GAUSSIAN_INVERSE, TCOD_DISTRIBUTION_GAUSSIAN_RANGE_INVERSE);
  TCOD_Random* ordered = TCOD_random_new_from_seed(TCOD_RNG_MT, 0);
  TCOD_Random* reversed = TCOD_random_new_from_seed(TCOD_RNG_MT, 0);
  TCOD_random_set_distribution(ordered, distribution);
  TCOD_random_set_distribution(reversed, distribution);
  for (int i = 0; i < 100; ++i) {
    REQUIRE(TCOD_random_get_int_mean(reversed, 10, 0, 3) == TCOD_random_get_int_mean(ordered, 0, 10, 3));
    REQUIRE(
        TCOD_random_get_float_mean(reversed, 10.0f, 0.0f, 3.0f) ==
        TCOD_random_get_float_mean(ordered, 0.0f, 10.0f, 3.0f));
    if (distribution == TCOD_DISTRIBUTION_GAUSSIAN_RANGE_INVERSE) {
      REQUIRE(TCOD_random_get_int(reversed, 10, 0) == TCOD_random_get_int(ordered, 0, 10));
      REQUIRE(TCOD_random_get_float(reversed, 10.0f, 0.0f) == TCOD_random_get_float(ordered, 0.0f, 10.0f));
    }
  }
  TCOD_random_delete(reversed);
  TCOD_random_delete(ordered);
}
