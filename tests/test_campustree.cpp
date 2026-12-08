#include "doctest.h"
#include "dsa/CampusTree.h"
#include <vector>

// a small piece of the real seed: NUST(1) -> Hostels(2) -> Amna(13), Khadija(14)
//                                         -> Food(3)    -> Fresh(10)
static void buildSample(CampusTree& t) {
    t.add(1, -1, "NUST");
    t.add(2, 1, "Hostels");
    t.add(3, 1, "Food");
    t.add(13, 2, "Amna Hostel");
    t.add(14, 2, "Khadija Hostel");
    t.add(10, 3, "Fresh");
}

TEST_CASE("CampusTree keeps children in order") {
    CampusTree t;
    buildSample(t);
    CHECK(t.rootId() == 1);
    CHECK(t.children(1) == std::vector<int>{2, 3});
    CHECK(t.children(2) == std::vector<int>{13, 14});
    CHECK(t.children(13).empty());
    CHECK(t.name(10) == "Fresh");
    CHECK(t.parentOf(10) == 3);
    CHECK(t.parentOf(1) == -1);
}

TEST_CASE("pathToRoot walks zone -> area -> campus") {
    CampusTree t;
    buildSample(t);
    CHECK(t.pathToRoot(14) == std::vector<int>{14, 2, 1});
    CHECK(t.pathToRoot(1) == std::vector<int>{1});
}

TEST_CASE("totalBelow adds up cats recursively") {
    CampusTree t;
    buildSample(t);
    t.addCats(13, 3);   // 3 cats at Amna
    t.addCats(14, 2);   // 2 at Khadija
    t.addCats(10, 4);   // 4 at Fresh
    CHECK(t.totalBelow(13) == 3);
    CHECK(t.totalBelow(2) == 5);
    CHECK(t.totalBelow(3) == 4);
    CHECK(t.totalBelow(1) == 9);
    t.addCats(14, -1);  // one wandered off from Khadija
    CHECK(t.totalBelow(1) == 8);
}

TEST_CASE("CampusTree refuses bad input") {
    CampusTree t;
    buildSample(t);
    CHECK_THROWS(t.add(7, 99, "Nowhere"));          // unknown parent
    CHECK_THROWS(t.add(13, 2, "Duplicate"));        // id already used
    CHECK_THROWS(t.add(8, -1, "Second campus"));    // only one root
    CHECK_THROWS(t.name(42));                       // unknown id
    CHECK_FALSE(t.contains(15));
}
