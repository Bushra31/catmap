#include "doctest.h"
#include "dsa/Stack.h"
#include <string>

TEST_CASE("the last thing pushed comes out first") {
    Stack<int> s;
    s.push(1);
    s.push(2);
    s.push(3);
    CHECK(s.size()==3);
    CHECK(s.top()==3);
    CHECK(s.pop()==3);
    CHECK(s.pop()==2);
    CHECK(s.pop()==1);
    CHECK(s.empty());
}

TEST_CASE("it works with names, like the ones waiting in the BST's in order walk") {
    Stack<std::string> waiting;   // going left down the tree: mano, then chai, then biscuit
    waiting.push("mano");
    waiting.push("chai");
    waiting.push("biscuit");
    CHECK(waiting.top()=="biscuit");   // the smallest name comes out first
    waiting.pop();
    CHECK(waiting.top()=="chai");
}

TEST_CASE("a copy has its own nodes") {
    Stack<int> a;
    a.push(1);
    a.push(2);
    a.push(3);
    Stack<int> b(a);   // deep copy
    CHECK(b.size()==3);
    CHECK(b.pop()==3);
    b.push(99);
    CHECK(a.size()==3);   // changing b didn't touch a
    CHECK(a.pop()==3);
    CHECK(a.pop()==2);
    CHECK(b.pop()==99);
    CHECK(b.pop()==2);
    CHECK(b.pop()==1);
    Stack<int> empty;
    Stack<int> copyOfEmpty(empty);
    CHECK(copyOfEmpty.empty());
}

TEST_CASE("an empty stack throws an error") {
    Stack<int> s;
    CHECK_THROWS(s.pop());
    CHECK_THROWS(s.top());
}

TEST_CASE("1000 pushes and pops come back in reverse order") {
    Stack<int> s;
    for (int i=0; i<1000; i++) {
        s.push(i);
    }
    for (int i=999; i>=0; i--) {
        CHECK(s.pop()==i);
    }
    CHECK(s.empty());
}
