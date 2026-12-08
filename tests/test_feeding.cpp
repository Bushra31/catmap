#include "doctest.h"
#include "Feeding.h"
#include <string>
#include <vector>

// midnight in Pakistan on some day, so the tests know where "today" starts
static const long long kMidnight = ((1795392000LL + 5 * 3600) / 86400) * 86400 - 5 * 3600;
static const long long kHour = 3600, kMinute = 60;

static void feed(Feeding& f, int cat, int user, long long time) {
    f.apply({ "FEED", std::to_string(cat), std::to_string(user), std::to_string(time) });
}

TEST_CASE("hunger goes green, orange, red as time passes") {
    Feeding f;
    long long t = kMidnight + 8 * kHour;
    CHECK(f.hunger(42, t) == "red");                    // never fed
    CHECK(f.lastFedAt(42) == 0);
    feed(f, 42, 7, t);
    CHECK(f.lastFedAt(42) == t);
    CHECK(f.hunger(42, t) == "green");
    CHECK(f.hunger(42, t + 3 * kHour - 1) == "green");
    CHECK(f.hunger(42, t + 3 * kHour) == "orange");
    CHECK(f.hunger(42, t + 6 * kHour - 1) == "orange");
    CHECK(f.hunger(42, t + 6 * kHour) == "red");
}

TEST_CASE("the 4th feeding in a Pakistan day asks first") {
    Feeding f;
    long long morning = kMidnight + 9 * kHour;
    feed(f, 42, 1, morning);
    feed(f, 42, 2, morning + 2 * kHour);
    CHECK(f.feedsToday(42, morning + 3 * kHour) == 2);
    CHECK_FALSE(f.shouldAsk(42, morning + 3 * kHour));
    feed(f, 42, 3, morning + 4 * kHour);
    CHECK(f.feedsToday(42, morning + 5 * kHour) == 3);
    CHECK(f.shouldAsk(42, morning + 5 * kHour));          // a 4th now would ask "feed anyway?"
    CHECK(f.feedsToday(42, kMidnight + 24 * kHour) == 0); // next day starts fresh
    CHECK(f.feedsToday(7, morning) == 0);                 // a cat nobody fed
}

TEST_CASE("the day changes at midnight Pakistan time, not UTC") {
    Feeding f;
    feed(f, 42, 1, kMidnight - 30 * kMinute);             // 11:30 pm
    feed(f, 42, 1, kMidnight + 30 * kMinute);             // 12:30 am, the next day
    CHECK(f.feedsToday(42, kMidnight + kHour) == 1);
}

TEST_CASE("one person can log 5 feedings in 10 minutes, not 6") {
    Feeding f;
    long long t = kMidnight + 12 * kHour;
    for (int i = 0; i < 5; i++) {
        CHECK(f.canFeed(7, t + i));
        feed(f, 10 + i, 7, t + i);
    }
    CHECK_FALSE(f.canFeed(7, t + 5));                     // a 6th inside 10 minutes
    CHECK_FALSE(f.canFeed(7, t + 5));                     // asking again doesn't change anything
    CHECK(f.canFeed(8, t + 5));                           // someone else is fine
    CHECK(f.canFeed(7, t + 10 * kMinute));                // the first one has left the window
}

TEST_CASE("feedings from the log count towards the limit after a restart") {
    Feeding f;                                            // like replaying the log at startup
    long long t = kMidnight + 12 * kHour;
    for (int i = 0; i < 5; i++) feed(f, 42, 3, t + i);
    CHECK_FALSE(f.canFeed(3, t + 60));
}

TEST_CASE("the hungry list comes off a min-heap, fed longest ago first") {
    Feeding f;
    long long t = kMidnight + 12 * kHour;
    feed(f, 1, 7, t - 1 * kHour);
    feed(f, 2, 7, t - 8 * kHour);
    feed(f, 3, 7, t - 4 * kHour);
    feed(f, 4, 7, t - 30 * kMinute);
    // cat 5 never fed, so it's the hungriest of all
    std::vector<std::string> steps;
    CHECK(f.hungriest({ 1, 2, 3, 4, 5 }, 3, &steps) == std::vector<int>{5, 2, 3});
    CHECK(steps.size() == 2);
    CHECK(f.hungriest({ 1, 4 }, 10) == std::vector<int>{1, 4});   // asks for more than there are
    CHECK(f.hungriest({}, 3).empty());
}

TEST_CASE("the activity feed keeps the last 10 things, newest first") {
    Feeding f;
    long long t = kMidnight + 10 * kHour;
    f.apply({ "CAT", "42", "11", "Biscuit", "42-1.jpg", "7", std::to_string(t) });
    f.apply({ "SIGHT", "42", "10", "7", std::to_string(t + 60) });
    feed(f, 42, 7, t + 120);
    std::vector<FeedEvent> r = f.recent();
    REQUIRE(r.size() == 3);
    CHECK(r[0].kind == "fed");
    CHECK(r[0].zoneId == -1);
    CHECK(r[1].kind == "seen");
    CHECK(r[1].zoneId == 10);
    CHECK(r[2].kind == "registered");
    CHECK(r[2].time == t);
    for (int i = 0; i < 12; i++) f.apply({ "SIGHT", "42", "12", "7", std::to_string(t + 200 + i) });
    CHECK(f.recent().size() == 10);
    CHECK(f.recent()[0].time == t + 211);
}

TEST_CASE("photos of cats eating can be taken down and put back") {
    Feeding f;
    CHECK(f.nextPhotoId() == 1);
    CHECK(f.apply({ "FEEDPHOTO", "1", "42", "f1.jpg", "7", "1795392000" }));
    f.apply({ "FEEDPHOTO", "2", "42", "f2.jpg", "8", "1795395600" });
    f.apply({ "FEEDPHOTO", "3", "43", "f3.jpg", "8", "1795399200" });
    CHECK(f.nextPhotoId() == 4);
    std::vector<FeedPhoto> p = f.photosFor(42);
    REQUIRE(p.size() == 2);
    CHECK(p[0].file == "f2.jpg");                         // newest first
    CHECK(f.apply({ "REMOVE", "feedphoto", "2", "1", "1795400000" }));
    CHECK(f.photo(2)->removed);
    f.apply({ "RESTORE", "feedphoto", "2", "1", "1795400100" });
    CHECK_FALSE(f.photo(2)->removed);
    CHECK_FALSE(f.apply({ "REMOVE", "cat", "42", "1", "1795400000" }));   // the cat module's line
    CHECK_THROWS(f.apply({ "REMOVE", "feedphoto", "99", "1", "1795400000" }));
    CHECK_THROWS(f.apply({ "FEEDPHOTO", "1", "44", "f4.jpg", "7", "1795392000" }));  // id already used
}

TEST_CASE("broken lines are refused and change nothing") {
    Feeding f;
    CHECK_THROWS(f.apply({ "FEED", "42", "7" }));              // a field missing
    CHECK_THROWS(f.apply({ "FEED", "cat", "7", "1795392000" }));
    CHECK_THROWS(f.apply({ "FEED", "42", "-1", "1795392000" }));
    CHECK(f.lastFedAt(42) == 0);
    CHECK(f.recent().empty());
    CHECK_FALSE(f.apply({ "TRAIT", "42", "1", "7", "on" }));    // someone else's line
}
