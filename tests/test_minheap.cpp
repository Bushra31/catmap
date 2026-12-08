#include "doctest.h"
#include "dsa/MinHeap.h"
#include <string>
#include <vector>

TEST_CASE("MinHeap returns the smallest key first") {
    MinHeap<std::string> heap;
    heap.push("Biscuit", 30);
    heap.push("Mano", 5);
    heap.push("Kali", 12);
    CHECK(heap.size() == 3);
    CHECK(heap.peek() == "Mano");
    CHECK(heap.pop() == "Mano");
    CHECK(heap.pop() == "Kali");
    CHECK(heap.pop() == "Biscuit");
    CHECK(heap.empty());
}

TEST_CASE("MinHeap pops many keys in increasing order") {
    MinHeap<int> heap;
    int keys[] = { 50, 3, 42, 17, 8, 99, 1, 23 };
    for (int k : keys) heap.push(k, k);
    int previous = -1;
    while (!heap.empty()) {
        int current = heap.pop();
        CHECK(current >= previous);
        previous = current;
    }
}

TEST_CASE("buildFrom gives the same order as push") {
    MinHeap<std::string> heap;
    heap.buildFrom({ "C", "A", "B" }, { 3, 1, 2 });
    CHECK(heap.pop() == "A");
    CHECK(heap.pop() == "B");
    CHECK(heap.pop() == "C");
}

TEST_CASE("Popping or peeking at an empty heap throws an error") {
    MinHeap<int> heap;
    CHECK_THROWS(heap.pop());
    CHECK_THROWS(heap.peek());
    CHECK_THROWS(heap.peekKey());
}

TEST_CASE("buildFrom refuses a different number of items and keys") {
    MinHeap<std::string> heap;
    CHECK_THROWS(heap.buildFrom({ "A", "B" }, { 1 }));
}
