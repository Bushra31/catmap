#include "doctest.h"
#include "dsa/BST.h"
#include <string>
#include <vector>

// builds the tree from the picture at the top of BST.h. mano goes in first so it's the root
void bstTestAddNames(BST<std::string,int>& tree) {
    tree.insert("mano",9);
    tree.insert("chai",4);
    tree.insert("tom",11);
    tree.insert("biscuit",2);
    tree.insert("ginger",12);
}

// the tree from the class exercise in the BST lecture:
//          10
//        /    \       put in as: 10 5 15 2 7 12 18 1 8 11 14
//       5      15
//      / \    /  \    in-order:  1 2 5 7 8 10 11 12 14 15 18
//     2   7  12   18
//    /     \ / \      pre-order: 10 5 2 1 7 8 15 12 11 14 18
//   1      8 11 14
void bstTestAddLectureTree(BST<int,int>& tree) {
    std::vector<int> input={10,5,15,2,7,12,18,1,8,11,14};
    for (int i=0; i<(int)input.size(); i++) {
        tree.insert(input[i],input[i]);
    }
}

TEST_CASE("an in-order walk gives the names A to Z") {
    BST<std::string,int> names;
    bstTestAddNames(names);
    CHECK(names.size()==5);
    CHECK(names.inOrderKeys()==std::vector<std::string>{"biscuit","chai","ginger","mano","tom"});
    CHECK(names.inOrderValues()==std::vector<int>{2,4,12,9,11});   // the cat ids, in name order
    CHECK(names.preOrderKeys()==std::vector<std::string>{"mano","chai","biscuit","ginger","tom"});
    CHECK(names.height()==3);
}

TEST_CASE("the class exercise from the lecture") {
    BST<int,int> tree;
    bstTestAddLectureTree(tree);
    CHECK(tree.inOrderKeys()==std::vector<int>{1,2,5,7,8,10,11,12,14,15,18});
    CHECK(tree.preOrderKeys()==std::vector<int>{10,5,2,1,7,8,15,12,11,14,18});
    CHECK(tree.height()==4);
}

TEST_CASE("contains, get and findAll") {
    BST<std::string,int> names;
    bstTestAddNames(names);
    CHECK(names.contains("ginger"));
    CHECK(names.contains("mano"));
    CHECK_FALSE(names.contains("simba"));
    CHECK(names.get("tom")==11);
    CHECK_THROWS(names.get("simba"));
    CHECK(names.findAll("chai")==std::vector<int>{4});
    CHECK(names.findAll("simba").empty());
}

TEST_CASE("two cats with the same name both stay in") {
    BST<std::string,int> names;
    bstTestAddNames(names);
    names.insert("biscuit",7);    // a second biscuit
    names.insert("biscuit",15);   // and a third
    CHECK(names.size()==7);
    CHECK(names.inOrderKeys()==std::vector<std::string>{"biscuit","biscuit","biscuit","chai","ginger","mano","tom"});
    CHECK(names.inOrderValues()==std::vector<int>{2,7,15,4,12,9,11});
    CHECK(names.findAll("biscuit")==std::vector<int>{2,7,15});
    CHECK(names.get("biscuit")==2);            // the one nearest the root
    CHECK(names.remove("biscuit",7));          // the id says which biscuit goes
    CHECK(names.findAll("biscuit")==std::vector<int>{2,15});
    CHECK_FALSE(names.remove("biscuit",7));    // already gone
    CHECK_FALSE(names.remove("chai",99));      // right name, wrong id
    CHECK(names.size()==6);
}

TEST_CASE("removing a leaf, a node with one child and nodes with two children") {
    BST<int,int> tree;
    bstTestAddLectureTree(tree);
    CHECK(tree.remove(1,1));     // a leaf
    CHECK(tree.preOrderKeys()==std::vector<int>{10,5,2,7,8,15,12,11,14,18});
    CHECK(tree.remove(7,7));     // one child, so 5 points straight at 8
    CHECK(tree.preOrderKeys()==std::vector<int>{10,5,2,8,15,12,11,14,18});
    CHECK(tree.remove(15,15));   // two children. the successor is 18, the smallest on its right
    CHECK(tree.preOrderKeys()==std::vector<int>{10,5,2,8,18,12,11,14});
    CHECK(tree.remove(10,10));   // the root, with two children. 11 moves up
    CHECK(tree.preOrderKeys()==std::vector<int>{11,5,2,8,18,12,14});
    CHECK(tree.inOrderKeys()==std::vector<int>{2,5,8,11,12,14,18});
    CHECK(tree.height()==4);
    CHECK(tree.size()==7);
    CHECK_FALSE(tree.remove(10,10));
    CHECK_FALSE(tree.remove(99,99));
}

TEST_CASE("taking out the root when it has one child or none") {
    BST<int,int> tree;
    tree.insert(5,5);
    tree.insert(3,3);
    CHECK(tree.remove(5,5));
    CHECK(tree.preOrderKeys()==std::vector<int>{3});
    CHECK(tree.remove(3,3));
    CHECK(tree.empty());
    CHECK(tree.size()==0);
    CHECK(tree.height()==0);
    tree.insert(8,8);   // still works after going empty
    CHECK(tree.inOrderKeys()==std::vector<int>{8});
}

TEST_CASE("renaming a cat is a remove then an insert") {
    BST<std::string,int> names;
    bstTestAddNames(names);
    CHECK(names.remove("ginger",12));
    names.insert("simba",12);
    CHECK(names.inOrderKeys()==std::vector<std::string>{"biscuit","chai","mano","simba","tom"});
    CHECK(names.inOrderValues()==std::vector<int>{2,4,9,12,11});
}

TEST_CASE("a copy has the same shape and its own nodes") {
    BST<std::string,int> a;
    bstTestAddNames(a);
    a.insert("biscuit",7);
    BST<std::string,int> b(a);   // deep copy
    CHECK(b.preOrderKeys()==a.preOrderKeys());
    CHECK(b.inOrderValues()==a.inOrderValues());
    CHECK(b.height()==a.height());
    b.remove("mano",9);
    b.insert("zara",20);
    CHECK(a.size()==6);          // changing b didn't touch a
    CHECK(a.contains("mano"));
    CHECK_FALSE(a.contains("zara"));
    CHECK(b.size()==6);
    CHECK_FALSE(b.contains("mano"));
    BST<int,int> lecture;
    bstTestAddLectureTree(lecture);
    lecture.remove(10,10);       // a shape you can't get from inserts alone
    lecture.remove(5,5);
    BST<int,int> lectureCopy(lecture);
    CHECK(lectureCopy.preOrderKeys()==lecture.preOrderKeys());
    BST<int,int> empty;
    BST<int,int> copyOfEmpty(empty);
    CHECK(copyOfEmpty.empty());
}

TEST_CASE("= copies too") {
    BST<std::string,int> a;
    bstTestAddNames(a);
    BST<std::string,int> b;
    b.insert("old",1);
    b=a;   // b's old node goes, then it gets its own copies of a's
    CHECK(b.preOrderKeys()==a.preOrderKeys());
    CHECK(b.size()==5);
    CHECK_FALSE(b.contains("old"));
    b.insert("zara",20);
    CHECK_FALSE(a.contains("zara"));
    BST<std::string,int>& sameTree=b;
    b=sameTree;   // b=b, through a reference so the compiler doesn't complain
    CHECK(b.size()==6);
    CHECK(b.contains("zara"));
    BST<std::string,int> empty;
    b=empty;
    CHECK(b.empty());
    b.insert("tom",11);   // still works after being emptied like that
    CHECK(b.get("tom")==11);
}

TEST_CASE("an empty tree") {
    BST<std::string,int> tree;
    CHECK(tree.empty());
    CHECK(tree.size()==0);
    CHECK(tree.height()==0);
    CHECK_FALSE(tree.contains("tom"));
    CHECK_THROWS(tree.get("tom"));
    CHECK_FALSE(tree.remove("tom",11));
    CHECK(tree.findAll("tom").empty());
    CHECK(tree.inOrderKeys().empty());
    CHECK(tree.inOrderValues().empty());
    CHECK(tree.preOrderKeys().empty());
}

TEST_CASE("still sorted after lots of inserts and removes in a jumbled order") {
    BST<int,int> tree;
    for (int i=0; i<101; i++) {
        int key=(i*37)%101;   // 0 to 100, each once, in a jumbled order
        tree.insert(key,key*10);
    }
    for (int i=0; i<101; i++) {
        int key=(i*53)%101;   // another jumbled order
        if (key%3==0) {
            CHECK(tree.remove(key,key*10));
        }
    }
    std::vector<int> keys=tree.inOrderKeys();
    std::vector<int> values=tree.inOrderValues();
    REQUIRE(keys.size()==67);   // 34 of the numbers 0 to 100 are multiples of 3
    REQUIRE(values.size()==67);
    int k=0;
    for (int key=0; key<=100; key++) {
        if (key%3!=0) {
            CHECK(keys[k]==key);
            CHECK(values[k]==key*10);
            k++;
        }
    }
    CHECK(tree.size()==67);
}

TEST_CASE("5000 keys that come in already sorted") {
    // every new key is the biggest so far, so each one goes right and the tree is one long line.
    // a recursive walk would go 5000 calls deep here, but the stack doesn't care
    BST<int,int> tree;
    for (int i=0; i<5000; i++) {
        tree.insert(i,i);
    }
    CHECK(tree.height()==5000);
    std::vector<int> keys=tree.inOrderKeys();
    REQUIRE(keys.size()==5000);
    bool sorted=true;
    for (int i=0; i<5000; i++) {
        if (keys[i]!=i) {
            sorted=false;
        }
    }
    CHECK(sorted);
    BST<int,int> copy(tree);
    CHECK(copy.height()==5000);
    CHECK(copy.size()==5000);
}
