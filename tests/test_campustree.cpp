#include "doctest.h"
#include "dsa/CampusTree.h"
#include <vector>

// Campus 1 -> areas 2 and 3 -> zones 4, 5 (in area 2) and 6 (in area 3)
static void buildSample(CampusTree& t) {
    t.add(1, -1, "CEME");
    t.add(2, 1, "Academic block");
    t.add(3, 1, "Hostels");
    t.add(4, 2, "Library");
    t.add(5, 2, "Cafeteria");
    t.add(6, 3, "Boys hostel");
}

TEST_CASE("CampusTree keeps children in order") {
    CampusTree t;
    buildSample(t);
    CHECK(t.rootId() == 1);
    CHECK(t.children(1) == std::vector<int>{2, 3});
    CHECK(t.children(2) == std::vector<int>{4, 5});
    CHECK(t.children(4).empty());
    CHECK(t.name(5) == "Cafeteria");
    CHECK(t.parentOf(5) == 2);
    CHECK(t.parentOf(1) == -1);
}

TEST_CASE("pathToRoot walks zone -> area -> campus") {
    CampusTree t;
    buildSample(t);
    CHECK(t.pathToRoot(5) == std::vector<int>{5, 2, 1});
    CHECK(t.pathToRoot(1) == std::vector<int>{1});
}

TEST_CASE("totalBelow adds up cats recursively") {
    CampusTree t;
    buildSample(t);
    t.addCats(4, 3);   // 3 cats in the library
    t.addCats(5, 2);   // 2 in the cafeteria
    t.addCats(6, 4);   // 4 in the boys hostel
    CHECK(t.totalBelow(4) == 3);
    CHECK(t.totalBelow(2) == 5);
    CHECK(t.totalBelow(3) == 4);
    CHECK(t.totalBelow(1) == 9);
    t.addCats(5, -1);  // one cat left the cafeteria
    CHECK(t.totalBelow(1) == 8);
}

TEST_CASE("CampusTree refuses bad input") {
    CampusTree t;
    buildSample(t);
    CHECK_THROWS(t.add(7, 99, "Nowhere"));      // unknown parent
    CHECK_THROWS(t.add(4, 2, "Duplicate"));     // id already used
    CHECK_THROWS(t.add(8, -1, "Second root"));  // only one root
    CHECK_THROWS(t.name(42));                   // unknown id
    CHECK_FALSE(t.contains(7));
}