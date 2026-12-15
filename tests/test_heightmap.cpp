#include <array>
#include <catch2/catch_all.hpp>
#include <cfloat>
#include <cmath>
#include <cstdlib>

#include "libtcod/heightmap.h"
#include "libtcod/heightmap.hpp"
#include "libtcod/mersenne.hpp"

TEST_CASE("Midpoint displacement seeds the working square corners", "[heightmap][midpoint]") {
  const auto dimensions =
      GENERATE(std::array{3, 3}, std::array{5, 5}, std::array{9, 9}, std::array{5, 9}, std::array{9, 5});
  const auto algorithm = GENERATE(TCOD_RNG_MT, TCOD_RNG_CMWC);
  const auto seed = GENERATE(0U, 42U);
  const auto roughness = GENERATE(0.4f, 0.6f);
  auto rng = TCODRandom{seed, algorithm};
  auto reference_rng = TCODRandom{seed, algorithm};
  reference_rng.getFloat(0.0f, 1.0f);  // Top-left seed.
  const auto top_right = reference_rng.getFloat(0.0f, 1.0f);
  const auto bottom_left = reference_rng.getFloat(0.0f, 1.0f);
  const auto bottom_right = reference_rng.getFloat(0.0f, 1.0f);
  auto hm = TCODHeightMap{dimensions[0], dimensions[1]};

  hm.midPointDisplacement(&rng, roughness);

  const int last = std::min(hm.w, hm.h) - 1;
  REQUIRE(hm.getValue(last, 0) == top_right);
  REQUIRE(hm.getValue(0, last) == bottom_left);
  REQUIRE(hm.getValue(last, last) == bottom_right);
}

TEST_CASE("Heightmap normalization preserves small nonconstant ranges", "[heightmap][normalize]") {
  auto hm = TCODHeightMap{2, 2};
  const float scale = GENERATE(1.0f, 1e-9f, 1e-20f, std::ldexp(1.0f, -140));
  const float offset = GENERATE(0.0f, 2.0f);
  hm.values[0] = offset * scale;
  hm.values[1] = (offset + 1.0f) * scale;
  hm.values[2] = (offset + 2.0f) * scale;
  hm.values[3] = (offset + 4.0f) * scale;
  hm.normalize(-1.0f, 1.0f);
  REQUIRE(hm.values[0] == -1.0f);
  REQUIRE(hm.values[1] == Catch::Approx(-0.5f).margin(1e-6));
  REQUIRE(hm.values[2] == Catch::Approx(0.0f).margin(1e-6));
  REQUIRE(hm.values[3] == 1.0f);
}

TEST_CASE("Heightmap normalization handles finite ranges wider than float", "[heightmap][normalize]") {
  auto hm = TCODHeightMap{3, 1};
  hm.values[0] = -FLT_MAX;
  hm.values[1] = 0.0f;
  hm.values[2] = FLT_MAX;
  hm.normalize(-1.0f, 1.0f);
  REQUIRE(hm.values[0] == -1.0f);
  REQUIRE(hm.values[1] == 0.0f);
  REQUIRE(hm.values[2] == 1.0f);
  hm.normalize(-FLT_MAX, FLT_MAX);
  REQUIRE(hm.values[0] == -FLT_MAX);
  REQUIRE(hm.values[1] == 0.0f);
  REQUIRE(hm.values[2] == FLT_MAX);
}

TEST_CASE("Heightmap normalization preserves unequal target endpoints", "[heightmap][normalize]") {
  auto hm = TCODHeightMap{2, 1};
  hm.values[0] = 0.0f;
  hm.values[1] = 1.0f;
  hm.normalize(-FLT_MAX, 1e-20f);
  REQUIRE(hm.values[0] == -FLT_MAX);
  REQUIRE(hm.values[1] == 1e-20f);
}

TEST_CASE("Heightmap normalization maps constant fields to the minimum", "[heightmap][normalize]") {
  auto hm = TCODHeightMap{2, 2};
  const float value = GENERATE(0.0f, 1e-20f, FLT_MAX);
  for (int i = 0; i < 4; ++i) hm.values[i] = value;
  hm.normalize(-1.0f, 1.0f);
  for (int i = 0; i < 4; ++i) REQUIRE(hm.values[i] == -1.0f);
}

TEST_CASE("Bezier carving includes its starting cell", "[heightmap][bezier]") {
  auto hm = TCODHeightMap{16, 12};
  int px[4] = {2, 5, 8, 11};
  int py[4] = {0, 0, 0, 0};
  const float depth = GENERATE(-2.0f, 2.0f);
  hm.digBezier(px, py, 0.25f, depth, 0.25f, depth);
  REQUIRE(hm.getValue(2, 0) == depth);
  REQUIRE(hm.getValue(3, 0) == depth);
  REQUIRE(hm.getValue(11, 0) == depth);
  REQUIRE(hm.getValue(2, 1) == 0.0f);
}

TEST_CASE("A stationary Bezier curve carves its starting hill", "[heightmap][bezier]") {
  auto hm = TCODHeightMap{8, 8};
  auto expected = TCODHeightMap{8, 8};
  int px[4] = {0, 0, 0, 0};
  int py[4] = {0, 0, 0, 0};
  const float depth = GENERATE(-3.0f, 3.0f);
  hm.digBezier(px, py, 0.5f, depth, 0.5f, depth);
  expected.digHill(0, 0, 0.5f, depth);
  for (int y = 0; y < hm.h; ++y) {
    for (int x = 0; x < hm.w; ++x) {
      REQUIRE(hm.getValue(x, y) == expected.getValue(x, y));
    }
  }
}

TEST_CASE("TCODHeightmap") {
  auto hm = TCODHeightMap(0, 0);  // Test zero size
  hm = TCODHeightMap(1, 1);  // Test assign new shape
  REQUIRE(hm.getValue(0, 0) == 0);
  hm.setValue(0, 0, 1.0f);  // Should be zeroed
  REQUIRE(hm.getValue(0, 0) == 1.0f);

  auto hm2 = TCODHeightMap(1, 1);
  hm2.setValue(0, 0, 3.0f);
  hm = hm2;  // Test same-size copy
  REQUIRE(hm.getValue(0, 0) == 3.0f);

  hm2 = TCODHeightMap(2, 3);
  hm2.setValue(0, 0, 4.0f);
  hm = std::move(hm2);  // Test move
  REQUIRE(hm.getValue(0, 0) == 4.0f);
  REQUIRE(hm.w == 2);
  REQUIRE(hm.h == 3);

  hm.clear();
  REQUIRE(hm.getValue(0, 0) == 0.0f);
}

TEST_CASE("TCODHeightmap::getMinMax", "[heightmap]") {
  auto empty = TCODHeightMap{0, 0};
  empty.getMinMax(NULL, NULL);

  float min = 0;
  float max = 0;
  empty.getMinMax(&min, &max);
  REQUIRE(min == FLT_MAX);
  REQUIRE(max == -FLT_MAX);

  auto zero_one = TCODHeightMap{2, 1};
  zero_one.setValue(1, 0, 1.0f);
  zero_one.getMinMax(NULL, NULL);
  zero_one.getMinMax(&min, NULL);
  zero_one.getMinMax(NULL, &max);
  REQUIRE(min == 0.0f);
  REQUIRE(max == 1.0f);
}

TEST_CASE("Heightmap normals preserve tilted planes at map edges", "[heightmap][normal]") {
  const int width = GENERATE(2, 5);
  const int height = GENERATE(2, 7);
  auto hm = TCODHeightMap{width, height};
  constexpr float slope_x = 0.125f;
  constexpr float slope_y = -0.0625f;
  for (int y = 0; y < height; ++y) {
    for (int x = 0; x < width; ++x) hm.setValue(x, y, 4 + slope_x * x + slope_y * y);
  }
  const float expected[] = {-255 * slope_x, -255 * slope_y, 16};
  const float length = std::sqrt(expected[0] * expected[0] + expected[1] * expected[1] + expected[2] * expected[2]);
  for (const float x : {0.f, 0.5f, width - 1.25f, width - 1.f}) {
    for (const float y : {0.f, 0.5f, height - 1.25f, height - 1.f}) {
      CAPTURE(width, height, x, y);
      float normal[3];
      hm.getNormal(x, y, normal, 0);
      for (int axis = 0; axis < 3; ++axis)
        REQUIRE(normal[axis] == Catch::Approx(expected[axis] / length).margin(1e-6f));
    }
  }
}

TEST_CASE("Heightmap normals keep submerged terrain flat at map edges", "[heightmap][normal]") {
  auto hm = TCODHeightMap{3, 3};
  for (int y = 0; y < hm.h; ++y) {
    for (int x = 0; x < hm.w; ++x) hm.setValue(x, y, static_cast<float>(x + y));
  }
  for (const float x : {0.f, 1.5f, 2.f}) {
    for (const float y : {0.f, 1.5f, 2.f}) {
      float normal[3];
      hm.getNormal(x, y, normal, 10);
      REQUIRE(normal[0] == 0);
      REQUIRE(normal[1] == 0);
      REQUIRE(normal[2] == 1);
    }
  }
}

TEST_CASE("Heightmap normals remain flat for a missing axis", "[heightmap][normal]") {
  const int width = GENERATE(1, 3);
  const int height = width == 1 ? 3 : 1;
  auto hm = TCODHeightMap{width, height};
  float normal[3];
  hm.getNormal(0, 0, normal, 0);
  REQUIRE(normal[0] == 0);
  REQUIRE(normal[1] == 0);
  REQUIRE(normal[2] == 1);
}

TEST_CASE("Interpolated values stay inside maps one cell wide or tall", "[heightmap][interpolate]") {
  const bool one_column = GENERATE(true, false);
  auto hm = one_column ? TCODHeightMap{1, 3} : TCODHeightMap{3, 1};
  hm.values[0] = 1e8f;
  hm.values[1] = 1.0f;
  hm.values[2] = 2.0f;
  for (const float t : {0.f, 1.f, 1.5f, 2.f, 3.f}) {
    const float x = one_column ? 0.f : t;
    const float y = one_column ? t : 0.f;
    CAPTURE(one_column, x, y);
    const float expected = t >= 2.f ? 2.0f : t == 1.5f ? 1.5f : t == 1.f ? 1.0f : 1e8f;
    REQUIRE(hm.getInterpolatedValue(x, y) == expected);
    REQUIRE(hm.getInterpolatedValue(one_column ? 5.f : x, one_column ? y : 5.f) == expected);
  }
  auto single = TCODHeightMap{1, 1};
  single.values[0] = 7.0f;
  REQUIRE(single.getInterpolatedValue(0.f, 0.f) == 7.0f);
  REQUIRE(single.getInterpolatedValue(0.5f, 2.f) == 7.0f);
}

TEST_CASE("TCOD_heightmap_kernel_transform null handling", "[heightmap][kernel]") {
  // Identity kernel for simple testing
  const int dx[] = {0};
  const int dy[] = {0};
  const float weight[] = {1.0f};

  SECTION("null heightmap does not crash") {
    // Should silently return without crashing
    TCOD_heightmap_kernel_transform(nullptr, 1, dx, dy, weight, -FLT_MAX, FLT_MAX);
  }
}

TEST_CASE("TCOD_heightmap_kernel_transform_out size mismatch", "[heightmap][kernel]") {
  const int dx[] = {0};
  const int dy[] = {0};
  const float weight[] = {1.0f};

  SECTION("mismatched sizes do nothing") {
    TCOD_heightmap_t* src = TCOD_heightmap_new(3, 3);
    TCOD_heightmap_t* dst = TCOD_heightmap_new(4, 4);
    REQUIRE(src != nullptr);
    REQUIRE(dst != nullptr);

    // Set a known value in dst
    TCOD_heightmap_set_value(dst, 0, 0, 99.0f);

    // Should silently return without modifying dst
    TCOD_heightmap_kernel_transform_out(src, dst, 1, dx, dy, weight, nullptr);

    // dst should be unchanged
    REQUIRE(TCOD_heightmap_get_value(dst, 0, 0) == 99.0f);

    TCOD_heightmap_delete(src);
    TCOD_heightmap_delete(dst);
  }

  SECTION("null src does nothing") {
    TCOD_heightmap_t* dst = TCOD_heightmap_new(3, 3);
    REQUIRE(dst != nullptr);
    TCOD_heightmap_set_value(dst, 0, 0, 99.0f);

    TCOD_heightmap_kernel_transform_out(nullptr, dst, 1, dx, dy, weight, nullptr);

    REQUIRE(TCOD_heightmap_get_value(dst, 0, 0) == 99.0f);
    TCOD_heightmap_delete(dst);
  }

  SECTION("null dst does nothing") {
    TCOD_heightmap_t* src = TCOD_heightmap_new(3, 3);
    REQUIRE(src != nullptr);

    // Should not crash
    TCOD_heightmap_kernel_transform_out(src, nullptr, 1, dx, dy, weight, nullptr);

    TCOD_heightmap_delete(src);
  }
}

TEST_CASE("TCOD_heightmap_kernel_transform basic functionality", "[heightmap][kernel]") {
  // 3x3 box blur kernel
  const int dx[] = {-1, 0, 1, -1, 0, 1, -1, 0, 1};
  const int dy[] = {-1, -1, -1, 0, 0, 0, 1, 1, 1};
  const float weight[] = {1, 1, 1, 1, 1, 1, 1, 1, 1};

  SECTION("in-place transform produces correct convolution") {
    TCOD_heightmap_t* hm = TCOD_heightmap_new(3, 3);
    REQUIRE(hm != nullptr);

    // Set center to 9, all others to 0
    // Expected result at center: (0+0+0+0+9+0+0+0+0)/9 = 1
    TCOD_heightmap_set_value(hm, 1, 1, 9.0f);

    TCOD_heightmap_kernel_transform(hm, 9, dx, dy, weight, -FLT_MAX, FLT_MAX);

    REQUIRE(TCOD_heightmap_get_value(hm, 1, 1) == Catch::Approx(1.0f));

    TCOD_heightmap_delete(hm);
  }

  SECTION("out-of-place transform produces correct convolution") {
    TCOD_heightmap_t* src = TCOD_heightmap_new(3, 3);
    TCOD_heightmap_t* dst = TCOD_heightmap_new(3, 3);
    REQUIRE(src != nullptr);
    REQUIRE(dst != nullptr);

    TCOD_heightmap_set_value(src, 1, 1, 9.0f);

    // NULL mask = transform all cells
    TCOD_heightmap_kernel_transform_out(src, dst, 9, dx, dy, weight, nullptr);

    // Source unchanged
    REQUIRE(TCOD_heightmap_get_value(src, 1, 1) == 9.0f);
    // Destination has convolved value
    REQUIRE(TCOD_heightmap_get_value(dst, 1, 1) == Catch::Approx(1.0f));

    TCOD_heightmap_delete(src);
    TCOD_heightmap_delete(dst);
  }
}

TEST_CASE("TCOD_heightmap_threshold_mask", "[heightmap][mask]") {
  SECTION("generates correct mask from threshold range") {
    TCOD_heightmap_t* hm = TCOD_heightmap_new(3, 3);
    REQUIRE(hm != nullptr);

    // Set values 0-8
    for (int y = 0; y < 3; y++) {
      for (int x = 0; x < 3; x++) {
        TCOD_heightmap_set_value(hm, x, y, (float)(x + y * 3));
      }
    }

    uint8_t* mask = (uint8_t*)malloc(9);
    REQUIRE(mask != nullptr);

    // Threshold for values [3, 5]
    TCOD_heightmap_threshold_mask(hm, mask, 3.0f, 5.0f);

    // Check mask: positions with values 3, 4, 5 should be 1, others 0
    REQUIRE(mask[0] == 0);  // value 0
    REQUIRE(mask[1] == 0);  // value 1
    REQUIRE(mask[2] == 0);  // value 2
    REQUIRE(mask[3] == 1);  // value 3
    REQUIRE(mask[4] == 1);  // value 4
    REQUIRE(mask[5] == 1);  // value 5
    REQUIRE(mask[6] == 0);  // value 6
    REQUIRE(mask[7] == 0);  // value 7
    REQUIRE(mask[8] == 0);  // value 8

    free(mask);
    TCOD_heightmap_delete(hm);
  }

  SECTION("null heightmap does not crash") {
    uint8_t mask[9] = {0};
    TCOD_heightmap_threshold_mask(nullptr, mask, 0.0f, 1.0f);
    // mask should be unchanged
    for (int i = 0; i < 9; i++) {
      REQUIRE(mask[i] == 0);
    }
  }

  SECTION("null mask does not crash") {
    TCOD_heightmap_t* hm = TCOD_heightmap_new(3, 3);
    REQUIRE(hm != nullptr);
    TCOD_heightmap_threshold_mask(hm, nullptr, 0.0f, 1.0f);
    TCOD_heightmap_delete(hm);
  }
}

TEST_CASE("TCOD_heightmap_kernel_transform minLevel/maxLevel filtering", "[heightmap][kernel]") {
  // 3x3 blur for actual transformation
  const int blur_dx[] = {-1, 0, 1, -1, 0, 1, -1, 0, 1};
  const int blur_dy[] = {-1, -1, -1, 0, 0, 0, 1, 1, 1};
  const float blur_weight[] = {1, 1, 1, 1, 1, 1, 1, 1, 1};

  SECTION("values outside range are unchanged in-place") {
    TCOD_heightmap_t* hm = TCOD_heightmap_new(3, 3);
    REQUIRE(hm != nullptr);

    // Set all cells
    for (int y = 0; y < 3; y++) {
      for (int x = 0; x < 3; x++) {
        TCOD_heightmap_set_value(hm, x, y, (float)(x + y * 3));  // 0-8
      }
    }

    // Only transform values in range [3, 5]
    TCOD_heightmap_kernel_transform(hm, 9, blur_dx, blur_dy, blur_weight, 3.0f, 5.0f);

    // Values 0, 1, 2, 6, 7, 8 should be unchanged
    REQUIRE(TCOD_heightmap_get_value(hm, 0, 0) == 0.0f);  // Was 0
    REQUIRE(TCOD_heightmap_get_value(hm, 1, 0) == 1.0f);  // Was 1
    REQUIRE(TCOD_heightmap_get_value(hm, 2, 0) == 2.0f);  // Was 2
    REQUIRE(TCOD_heightmap_get_value(hm, 0, 2) == 6.0f);  // Was 6
    REQUIRE(TCOD_heightmap_get_value(hm, 1, 2) == 7.0f);  // Was 7
    REQUIRE(TCOD_heightmap_get_value(hm, 2, 2) == 8.0f);  // Was 8

    // Values 3, 4, 5 should be transformed (blurred)
    // Position (0,1) was 3, now blurred with neighbors
    // Position (1,1) was 4, blur of 0-8 = 36/9 = 4 (coincidentally same)
    // Position (2,1) was 5, now blurred with neighbors
    // At least the edge values should change since they don't average to themselves
    REQUIRE(TCOD_heightmap_get_value(hm, 0, 1) != 3.0f);
    REQUIRE(TCOD_heightmap_get_value(hm, 2, 1) != 5.0f);

    TCOD_heightmap_delete(hm);
  }

  SECTION("mask controls which cells are transformed in _out variant") {
    TCOD_heightmap_t* src = TCOD_heightmap_new(3, 3);
    TCOD_heightmap_t* dst = TCOD_heightmap_new(3, 3);
    REQUIRE(src != nullptr);
    REQUIRE(dst != nullptr);

    // Set source values
    for (int y = 0; y < 3; y++) {
      for (int x = 0; x < 3; x++) {
        TCOD_heightmap_set_value(src, x, y, (float)(x + y * 3));
      }
    }

    // Create mask for values [3, 5]
    uint8_t* mask = (uint8_t*)malloc(9);
    REQUIRE(mask != nullptr);
    TCOD_heightmap_threshold_mask(src, mask, 3.0f, 5.0f);

    TCOD_heightmap_kernel_transform_out(src, dst, 9, blur_dx, blur_dy, blur_weight, mask);

    // Values outside range should be unmodified by the transform
    REQUIRE(TCOD_heightmap_get_value(dst, 0, 0) == 0.0f);
    REQUIRE(TCOD_heightmap_get_value(dst, 1, 0) == 0.0f);
    REQUIRE(TCOD_heightmap_get_value(dst, 2, 0) == 0.0f);
    REQUIRE(TCOD_heightmap_get_value(dst, 0, 2) == 0.0f);
    REQUIRE(TCOD_heightmap_get_value(dst, 1, 2) == 0.0f);
    REQUIRE(TCOD_heightmap_get_value(dst, 2, 2) == 0.0f);

    // Source unchanged
    REQUIRE(TCOD_heightmap_get_value(src, 0, 0) == 0.0f);
    REQUIRE(TCOD_heightmap_get_value(src, 1, 1) == 4.0f);

    free(mask);
    TCOD_heightmap_delete(src);
    TCOD_heightmap_delete(dst);
  }
}

TEST_CASE("TCOD_heightmap_kernel_transform edge handling", "[heightmap][kernel]") {
  // Kernel that extends beyond edges
  const int dx[] = {-1, 0, 1};
  const int dy[] = {0, 0, 0};
  const float weight[] = {1, 2, 1};

  SECTION("edge cells only use in-bounds neighbors") {
    TCOD_heightmap_t* hm = TCOD_heightmap_new(3, 1);
    REQUIRE(hm != nullptr);

    // Set values: [1, 2, 3]
    TCOD_heightmap_set_value(hm, 0, 0, 1.0f);
    TCOD_heightmap_set_value(hm, 1, 0, 2.0f);
    TCOD_heightmap_set_value(hm, 2, 0, 3.0f);

    TCOD_heightmap_kernel_transform(hm, 3, dx, dy, weight, -FLT_MAX, FLT_MAX);

    // Left edge: only center (weight 2) and right (weight 1) are in bounds
    // Result: (1*2 + 2*1) / (2+1) = 4/3
    REQUIRE(TCOD_heightmap_get_value(hm, 0, 0) == Catch::Approx(4.0f / 3.0f));

    // Center: all in bounds
    // Result: (1*1 + 2*2 + 3*1) / (1+2+1) = 8/4 = 2
    REQUIRE(TCOD_heightmap_get_value(hm, 1, 0) == Catch::Approx(2.0f));

    // Right edge: only left (weight 1) and center (weight 2) are in bounds
    // Result: (2*1 + 3*2) / (1+2) = 8/3
    REQUIRE(TCOD_heightmap_get_value(hm, 2, 0) == Catch::Approx(8.0f / 3.0f));

    TCOD_heightmap_delete(hm);
  }
}

TEST_CASE("Kernel transforms keep cells whose kernel is outside of the map", "[heightmap][kernel]") {
  // Horizontal neighbors only, a one column map has none of them
  const int dx[] = {-1, 1};
  const int dy[] = {0, 0};
  const float weight[] = {1, 1};
  TCOD_heightmap_t* hm = TCOD_heightmap_new(1, 3);
  REQUIRE(hm != nullptr);
  for (int y = 0; y < 3; ++y) TCOD_heightmap_set_value(hm, 0, y, (float)(y + 1));

  TCOD_heightmap_t* dst = TCOD_heightmap_new(1, 3);
  REQUIRE(dst != nullptr);
  TCOD_heightmap_kernel_transform_out(hm, dst, 2, dx, dy, weight, nullptr);
  TCOD_heightmap_kernel_transform(hm, 2, dx, dy, weight, -FLT_MAX, FLT_MAX);
  for (int y = 0; y < 3; ++y) {
    REQUIRE(TCOD_heightmap_get_value(dst, 0, y) == (float)(y + 1));
    REQUIRE(TCOD_heightmap_get_value(hm, 0, y) == (float)(y + 1));
  }
  TCOD_heightmap_delete(dst);
  TCOD_heightmap_delete(hm);
}

TEST_CASE("Kernel transforms keep cells whose kernel weights add up to zero", "[heightmap][kernel]") {
  const int dx[] = {0, 0};
  const int dy[] = {-1, 1};
  const float weight[] = {0, 0};
  TCOD_heightmap_t* hm = TCOD_heightmap_new(2, 3);
  REQUIRE(hm != nullptr);
  for (int y = 0; y < 3; ++y) {
    for (int x = 0; x < 2; ++x) TCOD_heightmap_set_value(hm, x, y, (float)(y * 2 + x + 1));
  }
  TCOD_heightmap_t* dst = TCOD_heightmap_new(2, 3);
  REQUIRE(dst != nullptr);
  TCOD_heightmap_kernel_transform_out(hm, dst, 2, dx, dy, weight, nullptr);
  TCOD_heightmap_kernel_transform(hm, 2, dx, dy, weight, -FLT_MAX, FLT_MAX);
  for (int y = 0; y < 3; ++y) {
    for (int x = 0; x < 2; ++x) {
      REQUIRE(TCOD_heightmap_get_value(dst, x, y) == (float)(y * 2 + x + 1));
      REQUIRE(TCOD_heightmap_get_value(hm, x, y) == (float)(y * 2 + x + 1));
    }
  }
  TCOD_heightmap_delete(dst);
  TCOD_heightmap_delete(hm);
}

TEST_CASE("Heightmap slopes are nonnegative inclinations", "[heightmap][slope]") {
  const auto axis = GENERATE(0, 1);
  const auto sign = GENERATE(-1.0f, 1.0f);
  TCODHeightMap plane{3, 3};
  for (int y = 0; y < 3; ++y) {
    for (int x = 0; x < 3; ++x) plane.setValue(x, y, sign * (axis == 0 ? x : y));
  }
  CHECK(plane.getSlope(1, 1) == Catch::Approx(std::atan(1.0f)));
  CHECK(plane.getSlope(0, 0) == Catch::Approx(std::atan(1.0f)));
}

TEST_CASE("Heightmap diagonal slopes use diagonal distance", "[heightmap][slope]") {
  TCODHeightMap plane{3, 3};
  for (int y = 0; y < 3; ++y) {
    for (int x = 0; x < 3; ++x) plane.setValue(x, y, (x + y) / std::sqrt(2.0f));
  }
  CHECK(plane.getSlope(1, 1) == Catch::Approx(std::atan(1.0f)));
}

TEST_CASE("Heightmap peaks and valleys have the same slope", "[heightmap][slope]") {
  const auto sign = GENERATE(-1.0f, 1.0f);
  TCODHeightMap hill{3, 3};
  hill.setValue(1, 1, sign);
  CHECK(hill.getSlope(1, 1) == Catch::Approx(std::atan(1.0f)));
}

TEST_CASE("Flat and isolated heightmap slopes stay zero", "[heightmap][slope]") {
  const auto width = GENERATE(1, 3);
  const auto height = GENERATE(1, 3);
  TCODHeightMap flat{width, height};
  flat.add(7.0f);
  for (int y = 0; y < height; ++y) {
    for (int x = 0; x < width; ++x) CHECK(flat.getSlope(x, y) == 0.0f);
  }
}
