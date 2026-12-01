#include "doctest.h"
#include "dsa/ZoneGraph.h"
#include <vector>

// Library(4) -3- Cafeteria(5) -7- Boys hostel(6) -2- Gate(7),
// plus a slow 12-minute path straight from 4 to 6.
static void buildSample(ZoneGraph& g) {
    g.addZone(4);
    g.addZone(5);
    g.addZone(6);
    g.addZone(7);
    g.addPath(4, 5, 3);
    g.addPath(5, 6, 7);
    g.addPath(4, 6, 12);
    g.addPath(6, 7, 2);
}

TEST_CASE("Dijkstra finds the shortest walking times") {
    ZoneGraph g;
    buildSample(g);
    std::vector<long long> d = g.dijkstra(4);
    CHECK(d[4] == 0);
    CHECK(d[5] == 3);
    CHECK(d[6] == 10);   // via the cafeteria (3 + 7), not the 12-minute path
    CHECK(d[7] == 12);
}

TEST_CASE("Paths work in both directions") {
    ZoneGraph g;
    buildSample(g);
    std::vector<long long> d = g.dijkstra(7);
    CHECK(d[4] == 12);
    CHECK(d[5] == 9);
}

TEST_CASE("A zone with no paths is unreachable until it gets one") {
    ZoneGraph g;
    buildSample(g);
    g.addZone(8);
    CHECK(g.dijkstra(4)[8] == ZoneGraph::UNREACHABLE);
    CHECK_FALSE(g.allReachable());
    g.addPath(7, 8, 1);
    CHECK(g.allReachable());
    CHECK(g.dijkstra(4)[8] == 13);
}

TEST_CASE("ZoneGraph refuses bad input") {
    ZoneGraph g;
    buildSample(g);
    CHECK_THROWS(g.addZone(4));          // already added
    CHECK_THROWS(g.addPath(4, 99, 5));   // unknown zone
    CHECK_THROWS(g.addPath(4, 5, 0));    // minutes must be positive
    CHECK_THROWS(g.addPath(4, 4, 5));    // same zone twice
    CHECK_THROWS(g.dijkstra(99));        // unknown start
}