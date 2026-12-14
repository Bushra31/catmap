#include "doctest.h"
#include "Accounts.h"
#include <string>
#include <vector>

void buildPlaces(Accounts& a) {
    a.apply({"CAMPUS","1","NUST"});
    a.apply({"AREA","2","1","Hostels"});
    a.apply({"AREA","3","1","Food"});
    a.apply({"ZONE","13","2","Amna Hostel"});
    a.apply({"ZONE","10","3","Fresh"});
    a.apply({"ZONE","19","2","Ghauri Hostel"});
    a.apply({"PATH","13","19","3"});
    a.apply({"PATH","19","10","1"});
}

TEST_CASE("places from the seed go into the tree and the graph") {
    Accounts a;
    buildPlaces(a);
    CHECK(a.campusName()=="NUST");
    CHECK(a.zoneIds()==std::vector<int>{13,10,19});
    CHECK(a.zoneName(10)=="Fresh");
    CHECK(a.isZone(19));
    CHECK_FALSE(a.isZone(2));   // an area, not a place
    CHECK(a.tree.pathToRoot(10)==std::vector<int>{10,3,1});
    CHECK(a.map.dijkstra(13)[10]==4);   // Amna -> Ghauri -> Fresh, 3 + 1
    CHECK(a.map.allReachable());
}

TEST_CASE("lines that aren't about places or people are left alone") {
    Accounts a;
    CHECK_FALSE(a.apply({"FEED","42","7","1795392000"}));
    CHECK_FALSE(a.apply({"SPOT","10","383","438","100","56","0","330","390"}));
}

TEST_CASE("broken place lines are refused") {
    Accounts a;
    buildPlaces(a);
    CHECK_THROWS(a.apply({"ZONE","11","3"}));               // a field missing
    CHECK_THROWS(a.apply({"ZONE","12","99","VC ground"}));  // no such area
    CHECK_THROWS(a.apply({"PATH","10","99","2"}));          // no such place
    CHECK_THROWS(a.apply({"AREA","x","1","Sports"}));       // not a number
    CHECK_THROWS(a.zoneName(99));
}

TEST_CASE("USER lines make people the browser can find again by token") {
    Accounts a;
    CHECK(a.nextUserId()==1);
    CHECK(a.apply({"USER","1","Ali","tok1","1795392000"}));
    a.apply({"USER","2","sara k","tok2","1795392100"});
    CHECK(a.userCount()==2);
    CHECK(a.nextUserId()==3);
    REQUIRE(a.userByToken("tok2")!=nullptr);
    CHECK(a.userByToken("tok2")->nickname=="sara k");
    CHECK(a.userByToken("nope")==nullptr);
    CHECK(a.userByToken("")==nullptr);
    CHECK(a.user(1)->joinedAt==1795392000);
    CHECK(a.user(5)==nullptr);
}

TEST_CASE("nicknames are unique, ignoring caps") {
    Accounts a;
    a.apply({"USER","1","Ali","tok1","1795392000"});
    CHECK(a.nicknameTaken("ali"));
    CHECK(a.nicknameTaken("ALI"));
    CHECK_FALSE(a.nicknameTaken("alia"));
    CHECK_THROWS(a.apply({"USER","1","Bilal","tok9","1795392000"}));   // id already used
}

TEST_CASE("nickname rules keep | < > out of the log and the pages") {
    Accounts a;
    CHECK(a.isValidNickname("Ali"));
    CHECK(a.isValidNickname("sara k"));
    CHECK(a.isValidNickname("cat_lover-2"));
    CHECK(a.isValidNickname("D'Souza"));
    CHECK_FALSE(a.isValidNickname(""));
    CHECK_FALSE(a.isValidNickname("a|b"));
    CHECK_FALSE(a.isValidNickname("<b>hi</b>"));
    CHECK_FALSE(a.isValidNickname("abcdefghijklmnopqrstu"));   // 21 characters
    CHECK(a.cleanNickname("  ali  ")=="ali");
    CHECK(a.cleanNickname("   ")=="");
    CHECK(a.cleanNickname("")=="");
}

TEST_CASE("ADMIN lines switch admin on and off") {
    Accounts a;
    a.apply({"USER","1","Ali","tok1","1795392000"});
    CHECK_FALSE(a.user(1)->admin);
    a.apply({"ADMIN","1","on","1795392500"});
    CHECK(a.user(1)->admin);
    a.apply({"ADMIN","1","off","1795393000"});
    CHECK_FALSE(a.user(1)->admin);
    CHECK_THROWS(a.apply({"ADMIN","7","on","1795393000"}));      // nobody with id 7
    CHECK_THROWS(a.apply({"ADMIN","1","maybe","1795393000"}));
}

TEST_CASE("tokens are 32 hex characters and don't repeat") {
    Accounts a;
    std::string t1=a.newToken();
    std::string t2=a.newToken();
    CHECK(t1.size()==32);
    CHECK(t1.find_first_not_of("0123456789abcdef")==std::string::npos);
    CHECK(t1!=t2);
}
