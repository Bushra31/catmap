#include "doctest.h"
#include "dsa/RateLimiter.h"

TEST_CASE("it allows up to the limit, then says no") {
    RateLimiter limit(5,600);   // at most 5 times in 10 minutes
    for (int i=0; i<5; i++) {
        CHECK(limit.allow(7,100+i));
    }
    CHECK_FALSE(limit.allow(7,110));   // a 6th inside the window
}

TEST_CASE("old times leave the window") {
    RateLimiter limit(5,600);
    for (int i=0; i<5; i++) {
        limit.allow(7,100+i);   // times 100 to 104
    }
    CHECK_FALSE(limit.allow(7,699));   // time 100 is still inside the window
    CHECK(limit.allow(7,700));         // now it's left
}

TEST_CASE("each person has their own limit") {
    RateLimiter limit(2,600);
    CHECK(limit.allow(1,100));
    CHECK(limit.allow(1,101));
    CHECK_FALSE(limit.allow(1,102));
    CHECK(limit.allow(2,102));   // user 2 isn't affected by user 1
}

TEST_CASE("a refused try doesn't get recorded") {
    RateLimiter limit(1,600);
    CHECK(limit.allow(3,0));
    CHECK_FALSE(limit.allow(3,300));   // refused, so 300 isn't kept
    CHECK(limit.allow(3,600));         // only time 0 had to run out
}

TEST_CASE("wouldAllow only checks, it doesn't record anything") {
    RateLimiter limit(2,600);
    CHECK(limit.wouldAllow(4,100));
    CHECK(limit.wouldAllow(4,100));   // asking twice doesn't use anything up
    limit.allow(4,100);
    limit.allow(4,101);
    CHECK_FALSE(limit.wouldAllow(4,102));
    CHECK(limit.wouldAllow(4,700));   // time 100 has left the window
    CHECK_THROWS(limit.wouldAllow(-1,100));
    CHECK_THROWS(RateLimiter(0,600));
}
