#include "doctest.h"
#include "dsa/EditDistance.h"
#include <string>
#include <vector>

TEST_CASE("edit distance of some small pairs") {
    CHECK(editDistance("","")==0);
    CHECK(editDistance("","abc")==3);   // put in 3 letters
    CHECK(editDistance("abc","")==3);   // take out 3
    CHECK(editDistance("chai","chai")==0);
    CHECK(editDistance("chai","chay")==1);   // change one
    CHECK(editDistance("mano","man")==1);    // take one out
    CHECK(editDistance("tom","toms")==1);    // put one in
}

TEST_CASE("the textbook example and the one the search uses") {
    CHECK(editDistance("kitten","sitting")==3);
    CHECK(editDistance("biskit","biscuit")==2);
    CHECK(editDistance("biscuit","biskit")==2);   // same both ways round
}

TEST_CASE("letters are compared exactly, so caps count") {
    CHECK(editDistance("Chai","chai")==1);
}

TEST_CASE("the table's bottom right corner is the distance") {
    std::vector<std::vector<int>> t=editTable("biskit","biscuit");
    REQUIRE(t.size()==7);       // 6 letters + the empty start
    REQUIRE(t[0].size()==8);    // 7 letters + the empty start
    CHECK(t[6][7]==2);
    CHECK(t[0][0]==0);
    CHECK(t[0][7]==7);          // the top row counts letters put in
    CHECK(t[6][0]==6);          // the left column counts letters taken out
    CHECK(t[3][3]==0);          // "bis" and "bis"
    for (int i=0; i<(int)t.size(); i++) {
        for (int j=0; j<(int)t[i].size(); j++) {
            CHECK(t[i][j]>=0);  // every slot got worked out
        }
    }
}

TEST_CASE("closest finds the nearest name within the limit") {
    std::vector<std::string> names={"biscuit","chai","ginger","mano","tom"};
    CHECK(closest("biskit",names,2)=="biscuit");
    CHECK(closest("chia",names,2)=="chai");
    CHECK(closest("xyzzy",names,2)=="");          // nothing within 2
    CHECK(closest("biskit",names,1)=="");         // biscuit is 2 away, that's too far now
    std::vector<std::string> none;
    CHECK(closest("biskit",none,2)=="");
}

TEST_CASE("closest keeps the earlier word on a tie") {
    std::vector<std::string> names={"mano","mani","tom"};
    CHECK(closest("manu",names,2)=="mano");   // mano and mani are both 1 away
}

TEST_CASE("closest skips words whose lengths are too different") {
    std::vector<std::string> names={"bo","biscuitbiscuitbiscuit"};
    std::string longTyping="";
    for (int i=0; i<2000; i++) {
        longTyping=longTyping+"z";   // someone holding a key down in the search box
    }
    CHECK(closest(longTyping,names,2)=="");
    CHECK(closest("b",names,2)=="bo");
}
