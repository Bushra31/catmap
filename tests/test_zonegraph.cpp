#include "doctest.h"
#include "dsa/ZoneGraph.h"
#include <vector>

// real walkways from the seed:
// Ghauri(19) -1- Fresh(10) -7- VC ground(12), Dining(20) -2- Ghauri(19),
// Dining(20) -6- VC ground(12), Sports complex(26) -2- Dining(20), Sports complex(26) -3- VC ground(12)
void buildWalkways(ZoneGraph& g) {
    g.addZone(10);
    g.addZone(12);
    g.addZone(19);
    g.addZone(20);
    g.addZone(26);
    g.addPath(19,10,1);
    g.addPath(10,12,7);
    g.addPath(20,19,2);
    g.addPath(20,12,6);
    g.addPath(26,20,2);
    g.addPath(26,12,3);
}

TEST_CASE("dijkstra finds the shortest walking times") {
    ZoneGraph g;
    buildWalkways(g);
    std::vector<long long> d=g.dijkstra(12);   // from VC ground
    CHECK(d[12]==0);
    CHECK(d[26]==3);
    CHECK(d[20]==5);   // through the sports complex (3 + 2), not the 6 minute walkway
    CHECK(d[19]==7);
    CHECK(d[10]==7);   // the straight walkway wins here (7, not 7 + 1 through Ghauri)
}

TEST_CASE("walkways work both ways") {
    ZoneGraph g;
    buildWalkways(g);
    std::vector<long long> d=g.dijkstra(10);   // from Fresh
    CHECK(d[19]==1);
    CHECK(d[20]==3);
    CHECK(d[26]==5);
    CHECK(d[12]==7);
}

TEST_CASE("a place with no walkways can't be reached till it gets one") {
    ZoneGraph g;
    buildWalkways(g);
    g.addZone(11);   // VC, no walkway yet
    CHECK(g.size()==6);
    CHECK(g.dijkstra(12)[11]==UNREACHABLE);
    CHECK_FALSE(g.allReachable());
    g.addPath(12,11,3);
    CHECK(g.allReachable());
    CHECK(g.dijkstra(12)[11]==3);
    CHECK(g.dijkstra(10)[11]==10);
}

TEST_CASE("bad input gets refused") {
    ZoneGraph g;
    buildWalkways(g);
    CHECK_THROWS(g.addZone(10));          // already added
    CHECK_THROWS(g.addPath(10,99,5));     // no such place
    CHECK_THROWS(g.addPath(10,12,0));     // minutes must be more than 0
    CHECK_THROWS(g.addPath(10,10,5));     // same place twice
    CHECK_THROWS(g.dijkstra(99));         // no such place to start from
}
