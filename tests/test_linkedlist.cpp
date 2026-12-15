#include "doctest.h"
#include "dsa/LinkedList.h"
#include <string>
#include <vector>

// a cut down cat, just to check a list inside a struct gets copied properly
struct ListTestCat {
    std::string name;
    LinkedList<std::string> timeline;
};

TEST_CASE("adding at the start and the end") {
    LinkedList<int> list;
    CHECK(list.empty());
    list.insertEnd(2);
    list.insertEnd(3);
    list.insertStart(1);
    CHECK(list.size()==3);
    CHECK(list.front()==1);
    CHECK(list.back()==3);
    CHECK(list.toVector()==std::vector<int>{1,2,3});
}

TEST_CASE("a cat's timeline, newest first") {
    LinkedList<std::string> timeline;
    timeline.insertStart("registered at Fresh");
    timeline.insertStart("seen at VC ground");
    timeline.insertStart("fed");
    CHECK(timeline.toVector()==std::vector<std::string>{"fed","seen at VC ground","registered at Fresh"});
    CHECK(timeline.back()=="registered at Fresh");   // the oldest thing is at the tail
}

TEST_CASE("inserting at a position") {
    LinkedList<int> list;
    list.insertAtPos(0,20);   // into an empty list
    list.insertAtPos(0,10);   // at the start
    list.insertAtPos(2,40);   // at the end
    list.insertAtPos(2,30);   // in the middle
    CHECK(list.toVector()==std::vector<int>{10,20,30,40});
    CHECK(list.back()==40);
    list.insertEnd(50);       // tail still points at the right node
    CHECK(list.toVector()==std::vector<int>{10,20,30,40,50});
    CHECK_THROWS(list.insertAtPos(-1,0));
    CHECK_THROWS(list.insertAtPos(7,0));
    CHECK(list.size()==5);
}

TEST_CASE("deleting from the start, the end and a position") {
    LinkedList<int> list;
    for (int i=1; i<=6; i++) {
        list.insertEnd(i);
    }
    list.deleteStart();    // 2 3 4 5 6
    list.deleteEnd();      // 2 3 4 5
    list.deleteAtPos(1);   // 2 4 5
    CHECK(list.toVector()==std::vector<int>{2,4,5});
    list.deleteAtPos(2);   // the last one, so tail has to move back
    CHECK(list.back()==4);
    list.insertEnd(9);
    CHECK(list.toVector()==std::vector<int>{2,4,9});
    list.deleteAtPos(0);
    list.deleteEnd();
    list.deleteEnd();      // down to nothing
    CHECK(list.empty());
    CHECK(list.size()==0);
    list.insertEnd(7);     // head and tail were both reset, so this still works
    CHECK(list.front()==7);
    CHECK(list.back()==7);
}

TEST_CASE("removing a value") {
    LinkedList<std::string> photos;
    photos.insertEnd("p1.jpg");
    photos.insertEnd("p2.jpg");
    photos.insertEnd("p3.jpg");
    photos.insertEnd("p4.jpg");
    CHECK(photos.remove("p2.jpg"));   // from the middle
    CHECK(photos.remove("p1.jpg"));   // the head
    CHECK(photos.remove("p4.jpg"));   // the tail
    CHECK_FALSE(photos.remove("p9.jpg"));
    CHECK(photos.toVector()==std::vector<std::string>{"p3.jpg"});
    photos.insertEnd("p5.jpg");       // tail moved back properly
    CHECK(photos.back()=="p5.jpg");
    CHECK(photos.size()==2);
    LinkedList<std::string> none;
    CHECK_FALSE(none.remove("p1.jpg"));
}

TEST_CASE("only the first copy of a value gets removed") {
    LinkedList<int> list;
    list.insertEnd(5);
    list.insertEnd(7);
    list.insertEnd(5);
    CHECK(list.remove(5));
    CHECK(list.toVector()==std::vector<int>{7,5});
}

TEST_CASE("get, set, indexOf and contains") {
    LinkedList<int> list;
    list.insertEnd(10);
    list.insertEnd(20);
    list.insertEnd(30);
    CHECK(list.get(0)==10);
    CHECK(list.get(2)==30);
    list.set(1,25);
    CHECK(list.get(1)==25);
    CHECK(list.indexOf(30)==2);
    CHECK(list.indexOf(99)==-1);
    CHECK(list.contains(10));
    CHECK_FALSE(list.contains(20));
    CHECK_THROWS(list.get(3));
    CHECK_THROWS(list.get(-1));
    CHECK_THROWS(list.set(5,1));
}

TEST_CASE("a copy has its own nodes") {
    LinkedList<int> a;
    a.insertEnd(1);
    a.insertEnd(2);
    a.insertEnd(3);
    LinkedList<int> b(a);   // deep copy
    CHECK(b.toVector()==a.toVector());
    b.insertEnd(4);
    b.set(0,100);
    b.deleteAtPos(1);
    CHECK(a.toVector()==std::vector<int>{1,2,3});   // changing b didn't touch a
    CHECK(b.toVector()==std::vector<int>{100,3,4});
    CHECK(b.back()==4);
    LinkedList<int> empty;
    LinkedList<int> copyOfEmpty(empty);
    CHECK(copyOfEmpty.empty());
    copyOfEmpty.insertEnd(1);
    CHECK(empty.empty());
}

TEST_CASE("= copies too") {
    LinkedList<std::string> a;
    a.insertEnd("chai");
    a.insertEnd("mano");
    LinkedList<std::string> b;
    b.insertEnd("old");
    b=a;   // b's old node goes, then it gets its own copies of a's
    CHECK(b.toVector()==std::vector<std::string>{"chai","mano"});
    b.insertEnd("tom");
    CHECK(a.size()==2);
    CHECK(b.back()=="tom");
    LinkedList<std::string>& sameList=b;
    b=sameList;   // b=b, through a reference so the compiler doesn't complain
    CHECK(b.toVector()==std::vector<std::string>{"chai","mano","tom"});
    LinkedList<std::string> empty;
    b=empty;
    CHECK(b.empty());
    b.insertEnd("biscuit");   // still works after being emptied like that
    CHECK(b.front()=="biscuit");
    CHECK(b.back()=="biscuit");
}

TEST_CASE("a struct holding a list copies its list properly") {
    ListTestCat a;
    a.name="Biscuit";
    a.timeline.insertStart("registered");
    ListTestCat b=a;   // copying the struct uses the list's copy constructor
    b.timeline.insertStart("fed");
    ListTestCat c;
    c=a;               // and this uses the list's =
    c.timeline.deleteStart();
    CHECK(a.timeline.size()==1);
    CHECK(b.timeline.size()==2);
    CHECK(c.timeline.empty());
    CHECK(c.name=="Biscuit");
}

TEST_CASE("an empty list throws errors") {
    LinkedList<int> list;
    CHECK_THROWS(list.deleteStart());
    CHECK_THROWS(list.deleteEnd());
    CHECK_THROWS(list.deleteAtPos(0));
    CHECK_THROWS(list.front());
    CHECK_THROWS(list.back());
    CHECK_THROWS(list.get(0));
    CHECK(list.toVector().empty());
}

TEST_CASE("1000 values in and out from both ends") {
    LinkedList<int> list;
    for (int i=0; i<1000; i++) {
        list.insertEnd(i);
    }
    CHECK(list.size()==1000);
    CHECK(list.get(500)==500);
    for (int i=0; i<1000; i++) {
        CHECK(list.front()==i);
        list.deleteStart();
    }
    CHECK(list.empty());
    for (int i=0; i<1000; i++) {
        list.insertStart(i);   // 999 ends up first
    }
    for (int i=0; i<1000; i++) {
        CHECK(list.back()==i);
        list.deleteEnd();
    }
    CHECK(list.empty());
}
