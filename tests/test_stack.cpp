#include "doctest.h"
#include "dsa/Stack.h"
#include <string>

TEST_CASE("Stack returns the last item pushed first") {
    Stack<int> s;
    s.push(1);
    s.push(2);
    s.push(3);
    CHECK(s.size() == 3);
    CHECK(s.top() == 3);
    CHECK(s.pop() == 3);
    CHECK(s.pop() == 2);
    CHECK(s.pop() == 1);
    CHECK(s.empty());
}

TEST_CASE("Stack works with strings, like names waiting in the BST's in-order walk") {
    Stack<std::string> waiting;      // going left down the tree: mano, then chai, then biscuit
    waiting.push("mano");
    waiting.push("chai");
    waiting.push("biscuit");
    CHECK(waiting.top() == "biscuit");   // the smallest name comes out first
    waiting.pop();
    CHECK(waiting.top() == "chai");
}

TEST_CASE("Empty stack throws an error") {
    Stack<int> s;
    CHECK_THROWS(s.pop());
    CHECK_THROWS(s.top());
}

TEST_CASE("1000 pushes and pops come back in reverse order") {
    Stack<int> s;
    for (int i = 0; i < 1000; i++) s.push(i);
    for (int i = 999; i >= 0; i--) CHECK(s.pop() == i);
    CHECK(s.empty());
}