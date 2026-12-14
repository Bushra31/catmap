#include "doctest.h"
#include "dsa/Queue.h"
#include <string>
#include <vector>

TEST_CASE("first in, first out") {
    CircularQueue<int> q(5);
    q.push(1);
    q.push(2);
    q.push(3);
    CHECK(q.size()==3);
    CHECK(q.capacity()==5);
    CHECK(q.oldest()==1);
    CHECK(q.newest()==3);
    CHECK(q.pop()==1);
    CHECK(q.pop()==2);
    CHECK(q.pop()==3);
    CHECK(q.empty());
}

TEST_CASE("when it's full the oldest item drops off") {
    CircularQueue<int> q(10);
    for (int i=1; i<=13; i++) {
        q.push(i);   // 3 more than it holds
    }
    CHECK(q.full());
    CHECK(q.size()==10);
    CHECK(q.oldest()==4);   // 1, 2 and 3 got pushed out
    CHECK(q.newest()==13);
    CHECK(q.newestFirst()==std::vector<int>{13,12,11,10,9,8,7,6,5,4});
}

TEST_CASE("the front and back wrap round the array") {
    CircularQueue<int> q(3);
    q.push(1);
    q.push(2);
    CHECK(q.pop()==1);
    q.push(3);
    q.push(4);   // this one goes in slot 0 again
    CHECK(q.newestFirst()==std::vector<int>{4,3,2});
    CHECK(q.pop()==2);
    CHECK(q.pop()==3);
    CHECK(q.pop()==4);
    CHECK(q.empty());
}

TEST_CASE("it works for the activity feed's lines") {
    CircularQueue<std::string> feed(2);
    feed.push("Biscuit was seen at Fresh");
    feed.push("Biscuit was fed");
    feed.push("Chai was seen at VC ground");
    CHECK(feed.newestFirst()==std::vector<std::string>{"Chai was seen at VC ground","Biscuit was fed"});
}

TEST_CASE("a copy has its own array") {
    CircularQueue<int> a(3);
    a.push(1);
    a.push(2);
    CircularQueue<int> b(a);   // deep copy
    b.push(3);
    b.push(4);
    CHECK(a.newestFirst()==std::vector<int>{2,1});   // a didn't change
    CHECK(b.newestFirst()==std::vector<int>{4,3,2});
}

TEST_CASE("empty queues and bad sizes throw errors") {
    CircularQueue<int> q(2);
    CHECK_THROWS(q.pop());
    CHECK_THROWS(q.oldest());
    CHECK_THROWS(q.newest());
    CHECK(q.newestFirst().empty());
    CHECK_THROWS(CircularQueue<int>(0));
    CHECK_THROWS(CircularQueue<int>(-3));
}

TEST_CASE("1000 pushes into a queue of 10 keep the last 10") {
    CircularQueue<int> q(10);
    for (int i=0; i<1000; i++) {
        q.push(i);
    }
    CHECK(q.size()==10);
    for (int i=990; i<1000; i++) {
        CHECK(q.pop()==i);
    }
    CHECK(q.empty());
}
