#include "doctest.h"
#include "Community.h"
#include <string>
#include <vector>

// four of the traits from the seed
void communityTestDefine(Community& c) {
    c.apply({"TRAITDEF","1","friendly","personality","Happy to be petted."});
    c.apply({"TRAITDEF","2","shy","personality","Give it space and let it come to you."});
    c.apply({"TRAITDEF","3","playful","personality","Loves chasing a leaf or a string."});
    c.apply({"TRAITDEF","4","foodie","habit","Comes running at meal times, so don't overfeed it."});
}

void communityTestTap(Community& c,int cat,int trait,int user,std::string onOff) {
    c.apply({"TRAIT",std::to_string(cat),std::to_string(trait),std::to_string(user),onOff});
}

// the labels of a list of traits, like {"friendly","shy"}
std::vector<std::string> communityTestLabels(std::vector<Trait> list) {
    std::vector<std::string> labels;
    for (int i=0; i<(int)list.size(); i++) {
        labels.push_back(list[i].label);
    }
    return labels;
}

TEST_CASE("TRAITDEF adds traits in the order they come") {
    Community c;
    CHECK(c.allTraits().empty());
    communityTestDefine(c);
    std::vector<Trait> all=c.allTraits();
    CHECK(communityTestLabels(all)==std::vector<std::string>{"friendly","shy","playful","foodie"});
    CHECK(all[3].kind=="habit");
    CHECK(all[3].careTip=="Comes running at meal times, so don't overfeed it.");
    CHECK(c.isTrait(2));
    CHECK_FALSE(c.isTrait(9));
}

TEST_CASE("bad TRAITDEF lines are refused") {
    Community c;
    communityTestDefine(c);
    CHECK_THROWS(c.apply({"TRAITDEF","1","again","personality","tip"}));   // id already used
    CHECK_THROWS(c.apply({"TRAITDEF","0","zero","personality","tip"}));
    CHECK_THROWS(c.apply({"TRAITDEF","5","","personality","tip"}));        // no label
    CHECK_THROWS(c.apply({"TRAITDEF","5","grumpy","mood","tip"}));         // not a kind we know
    CHECK_THROWS(c.apply({"TRAITDEF","5","grumpy","personality"}));        // a field missing
    CHECK(c.allTraits().size()==4);
}

TEST_CASE("on adds one, and the same person saying on again changes nothing") {
    Community c;
    communityTestDefine(c);
    communityTestTap(c,42,1,7,"on");
    CHECK(c.agreeCount(42,1)==1);
    CHECK(c.doesAgree(42,1,7));
    communityTestTap(c,42,1,7,"on");
    CHECK(c.agreeCount(42,1)==1);
    communityTestTap(c,42,1,8,"on");   // someone else
    CHECK(c.agreeCount(42,1)==2);
    CHECK(c.agreeCount(43,1)==0);      // a different cat isn't touched
    CHECK(c.agreeCount(42,2)==0);      // nor a different trait
}

TEST_CASE("off takes it back, and an off with nothing to take back changes nothing") {
    Community c;
    communityTestDefine(c);
    communityTestTap(c,42,1,7,"on");
    communityTestTap(c,42,1,8,"on");
    communityTestTap(c,42,1,7,"off");
    CHECK(c.agreeCount(42,1)==1);
    CHECK_FALSE(c.doesAgree(42,1,7));
    CHECK(c.doesAgree(42,1,8));
    communityTestTap(c,42,1,7,"off");   // already taken back
    communityTestTap(c,42,2,7,"off");   // never agreed
    CHECK(c.agreeCount(42,1)==1);
    CHECK(c.agreeCount(42,2)==0);
    communityTestTap(c,42,1,8,"off");
    CHECK(c.agreeCount(42,1)==0);
    communityTestTap(c,42,1,8,"on");    // and back on again
    CHECK(c.agreeCount(42,1)==1);
}

TEST_CASE("traitsFor shows the tagged traits in defined order, with counts and mine") {
    Community c;
    communityTestDefine(c);
    communityTestTap(c,42,4,7,"on");
    communityTestTap(c,42,1,8,"on");
    communityTestTap(c,42,1,9,"on");
    std::vector<TraitView> list=c.traitsFor(42,7);
    REQUIRE(list.size()==2);
    CHECK(list[0].trait.label=="friendly");   // defined before foodie, even though foodie got tagged first
    CHECK(list[0].count==2);
    CHECK_FALSE(list[0].mine);                // user 7 didn't agree with friendly
    CHECK(list[1].trait.label=="foodie");
    CHECK(list[1].count==1);
    CHECK(list[1].mine);
    CHECK(c.traitsFor(99,7).empty());         // a cat nobody tagged
}

TEST_CASE("otherTraits lists the ones nobody tagged yet") {
    Community c;
    communityTestDefine(c);
    communityTestTap(c,42,1,7,"on");
    communityTestTap(c,42,3,7,"on");
    CHECK(communityTestLabels(c.otherTraits(42))==std::vector<std::string>{"shy","foodie"});
    communityTestTap(c,42,3,7,"off");   // back to nobody, so playful is available again
    CHECK(communityTestLabels(c.otherTraits(42))==std::vector<std::string>{"shy","playful","foodie"});
    CHECK(c.otherTraits(99).size()==4);
}

TEST_CASE("tapLine writes on, or off when that person already agrees") {
    Community c;
    communityTestDefine(c);
    CHECK(c.tapLine(42,1,7)=="TRAIT|42|1|7|on");
    communityTestTap(c,42,1,7,"on");
    CHECK(c.tapLine(42,1,7)=="TRAIT|42|1|7|off");
    CHECK(c.tapLine(42,1,8)=="TRAIT|42|1|8|on");   // someone else hasn't agreed yet
    CHECK_THROWS(c.tapLine(42,99,7));
}

TEST_CASE("bad TRAIT lines are refused and change nothing") {
    Community c;
    communityTestDefine(c);
    CHECK_THROWS(c.apply({"TRAIT","42","99","7","on"}));    // no trait 99
    CHECK_THROWS(c.apply({"TRAIT","42","1","7","yes"}));    // only on or off
    CHECK_THROWS(c.apply({"TRAIT","0","1","7","on"}));      // bad cat
    CHECK_THROWS(c.apply({"TRAIT","42","1","-1","on"}));    // bad user
    CHECK_THROWS(c.apply({"TRAIT","42","1","7"}));          // a field missing
    CHECK(c.agreeCount(42,1)==0);
}

TEST_CASE("lines for other modules aren't ours") {
    Community c;
    CHECK_FALSE(c.apply({"CAT","1","10","Biscuit","","1","1795392000"}));
    CHECK_FALSE(c.apply({"FEED","1","1","1795392000"}));
    CHECK_FALSE(c.apply({"ZONE","10","3","Fresh"}));
}

TEST_CASE("lots of people agreeing and taking it back") {
    Community c;
    communityTestDefine(c);
    for (int user=0; user<200; user++) {
        communityTestTap(c,42,1,user,"on");
    }
    CHECK(c.agreeCount(42,1)==200);
    for (int user=0; user<200; user=user+2) {
        communityTestTap(c,42,1,user,"off");
    }
    CHECK(c.agreeCount(42,1)==100);
    CHECK(c.doesAgree(42,1,1));
    CHECK_FALSE(c.doesAgree(42,1,2));
}

// gets n different people to agree cat has trait
void communityTestAgree(Community& c,int cat,int trait,int n) {
    for (int user=1; user<=n; user++) {
        communityTestTap(c,cat,trait,user,"on");
    }
}

TEST_CASE("badges need 3 people, and come most agreed first") {
    Community c;
    communityTestDefine(c);
    communityTestAgree(c,42,1,4);   // friendly 4
    communityTestAgree(c,42,2,2);   // shy 2, not enough for a badge
    communityTestAgree(c,42,4,5);   // foodie 5
    std::vector<TraitView> b=c.badges(42);
    REQUIRE(b.size()==2);
    CHECK(b[0].trait.label=="foodie");
    CHECK(b[0].count==5);
    CHECK(b[1].trait.label=="friendly");
    CHECK(c.badges(99).empty());
}

TEST_CASE("badges with the same count stay in defined order, and there are at most 3") {
    Community c;
    communityTestDefine(c);
    communityTestAgree(c,42,4,3);   // foodie 3
    communityTestAgree(c,42,2,3);   // shy 3
    communityTestAgree(c,42,1,3);   // friendly 3
    communityTestAgree(c,42,3,6);   // playful 6
    std::vector<TraitView> b=c.badges(42);
    REQUIRE(b.size()==3);
    CHECK(b[0].trait.label=="playful");
    CHECK(b[1].trait.label=="friendly");   // friendly, shy, foodie all have 3: defined order
    CHECK(b[2].trait.label=="shy");        // foodie was 4th, so it doesn't make the top 3
}

TEST_CASE("a badge goes away when people take it back") {
    Community c;
    communityTestDefine(c);
    communityTestAgree(c,42,1,3);
    CHECK(c.badges(42).size()==1);
    communityTestTap(c,42,1,2,"off");
    CHECK(c.badges(42).empty());
}

TEST_CASE("catsWithTrait comes back sorted, and a cat leaves when nobody agrees any more") {
    Community c;
    communityTestDefine(c);
    communityTestTap(c,50,4,1,"on");
    communityTestTap(c,7,4,1,"on");
    communityTestTap(c,23,4,2,"on");
    communityTestTap(c,23,4,3,"on");   // a second person, the cat's only in the list once
    CHECK(c.catsWithTrait(4)==std::vector<int>{7,23,50});
    communityTestTap(c,23,4,2,"off");
    CHECK(c.catsWithTrait(4)==std::vector<int>{7,23,50});   // user 3 still agrees
    communityTestTap(c,23,4,3,"off");
    CHECK(c.catsWithTrait(4)==std::vector<int>{7,50});
    CHECK(c.catsWithTrait(2).empty());    // a trait nobody used
    CHECK(c.catsWithTrait(99).empty());   // no such trait
}

TEST_CASE("the under the hood lines") {
    Community c;
    communityTestDefine(c);
    communityTestAgree(c,42,2,3);   // shy 3
    communityTestAgree(c,42,1,4);   // friendly 4
    std::vector<std::string> lines=c.rankingWorkings(42);
    REQUIRE(lines.size()==3);
    CHECK(lines[1]=="  before: friendly 4, shy 3");   // defined order
    CHECK(lines[2]=="  after:  friendly 4, shy 3");
    communityTestAgree(c,42,2,5);   // shy goes up to 5
    lines=c.rankingWorkings(42);
    CHECK(lines[1]=="  before: friendly 4, shy 5");
    CHECK(lines[2]=="  after:  shy 5, friendly 4");
    CHECK(c.rankingWorkings(99)[1]=="  before: (none)");
    CHECK(c.pickerWorkings(2)=="hash map: trait 2 -> 1 cat id(s), O(1) average, then merge sorted by id");
}

