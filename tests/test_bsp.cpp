
#include <catch2/catch_all.hpp>
#include <libtcod/bsp.hpp>

TEST_CASE("BSP traversal") {
  auto root = TCODBsp{};
  root.splitOnce(0, 0);
  root.getLeft()->splitOnce(0, 0);

  auto pre_order = std::vector<TCODBsp*>{};
  REQUIRE(root.traversePreOrder([&](TCODBsp& node) { pre_order.push_back(&node); }));
  REQUIRE(pre_order.at(0) == &root);
  REQUIRE(pre_order.at(1) == root.getLeft());
  REQUIRE(pre_order.at(2) == root.getLeft()->getLeft());
  REQUIRE(pre_order.at(3) == root.getLeft()->getRight());
  REQUIRE(pre_order.at(4) == root.getRight());
  REQUIRE(root.traverseInOrder([&](TCODBsp&) { return true; }));
  REQUIRE(root.traversePostOrder([&](TCODBsp&) { return true; }));
  REQUIRE(root.traverseLevelOrder([&](TCODBsp&) { return true; }));
  REQUIRE(root.traverseInvertedLevelOrder([&](TCODBsp&) { return true; }));
};

TEST_CASE("BSP split recursive keeps the minimum width") {
  // Too narrow to split vertically, but wide enough to go over the horizontal ratio.
  for (uint32_t seed = 0; seed < 20; ++seed) {
    TCODRandom rng{seed};
    auto root = TCODBsp{0, 0, 8, 4};
    root.splitRecursive(&rng, 1, 5, 1, 1.5f, 1.5f);
    REQUIRE(root.getLeft());
    CHECK(root.horizontal);
    CHECK(root.getLeft()->w == 8);
    CHECK(root.getLeft()->h >= 1);
    CHECK(root.getRight()->h >= 1);
  }
  for (uint32_t seed = 0; seed < 20; ++seed) {
    TCOD_Random* rng = TCOD_random_new_from_seed(TCOD_RNG_MT, seed);
    TCOD_bsp_t* root = TCOD_bsp_new_with_size(0, 0, 8, 4);
    TCOD_bsp_split_recursive(root, rng, 1, 5, 1, 1.5f, 1.5f);
    REQUIRE(TCOD_bsp_left(root));
    CHECK(root->horizontal);
    CHECK(TCOD_bsp_left(root)->w == 8);
    CHECK(TCOD_bsp_left(root)->h >= 1);
    CHECK(TCOD_bsp_right(root)->h >= 1);
    TCOD_bsp_delete(root);
    TCOD_random_delete(rng);
  }
}
