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

TEST_CASE("Dice strings without a d stop at their end") {
  // A second string after the terminator would be read as the faces and modifier if the parser stepped over it.
  const char dice_str[] = {'4', '\0', '+', '7', '\0'};
  const TCOD_dice_t dice = TCOD_random_dice_new(dice_str);
  REQUIRE(dice.nb_rolls == 4);
  REQUIRE(dice.nb_faces == 0);
  REQUIRE(dice.addsub == 0.0f);
  REQUIRE(dice.multiplier == 1.0f);
}
