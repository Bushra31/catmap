#include "doctest.h"
#include "dsa/MinHeap.h"
#include <string>
#include <vector>

TEST_CASE("the smallest key comes out first") {
    MinHeap<std::string> heap;
    heap.push("Biscuit",30);
    heap.push("Mano",5);
    heap.push("Kali",12);
    CHECK(heap.size()==3);
    CHECK(heap.peek()=="Mano");
    CHECK(heap.peekKey()==5);
    CHECK(heap.pop()=="Mano");
    CHECK(heap.pop()=="Kali");
    CHECK(heap.pop()=="Biscuit");
    CHECK(heap.empty());
}

TEST_CASE("lots of keys come out smallest to biggest") {
    MinHeap<int> heap;
    int keys[8]={50,3,42,17,8,99,1,23};
    for (int i=0; i<8; i++) {
        heap.push(keys[i],keys[i]);
    }
    int previous=-1;
    while (!heap.empty()) {
        int current=heap.pop();
        CHECK(current>=previous);
        previous=current;
    }
}

TEST_CASE("buildFrom gives the same order as pushing one by one") {
    MinHeap<std::string> heap;
    heap.buildFrom({"C","A","B"},{3,1,2});
    CHECK(heap.size()==3);
    CHECK(heap.pop()=="A");
    CHECK(heap.pop()=="B");
    CHECK(heap.pop()=="C");
}

TEST_CASE("an empty heap throws an error") {
    MinHeap<int> heap;
    CHECK_THROWS(heap.pop());
    CHECK_THROWS(heap.peek());
    CHECK_THROWS(heap.peekKey());
}

TEST_CASE("buildFrom needs one key for every item") {
    MinHeap<std::string> heap;
    CHECK_THROWS(heap.buildFrom({"A","B"},{1}));
}
