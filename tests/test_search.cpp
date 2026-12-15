#include "doctest.h"
#include "dsa/Search.h"
#include <string>
#include <vector>

// the names A to Z and their cat ids, the way the cats module hands them over
std::vector<std::string> searchTestNames() {
    std::vector<std::string> names={"biscuit","bisku","chai","ginger","mano","mano","tom"};
    return names;
}

std::vector<int> searchTestIds() {
    std::vector<int> ids={2,8,4,5,1,9,3};
    return ids;
}

TEST_CASE("binary search finds the first, a middle and the last item") {
    std::vector<int> numbers={3,8,15,22,40,41,77};
    CHECK(binarySearch(numbers,3)==0);
    CHECK(binarySearch(numbers,22)==3);
    CHECK(binarySearch(numbers,77)==6);
    CHECK(binarySearch(numbers,10)==-1);   // in between two of them
    CHECK(binarySearch(numbers,1)==-1);    // before all of them
    CHECK(binarySearch(numbers,99)==-1);   // after all of them
    std::vector<int> none;
    CHECK(binarySearch(none,5)==-1);
    std::vector<std::string> names=searchTestNames();
    CHECK(binarySearch(names,std::string("ginger"))==3);
}

TEST_CASE("firstAtLeast gives where a name is, or where it would go") {
    std::vector<std::string> names=searchTestNames();
    std::vector<std::string> steps;
    CHECK(firstAtLeast(names,"chai",steps)==2);
    CHECK(firstAtLeast(names,"c",steps)==2);       // c would go just before chai
    CHECK(firstAtLeast(names,"a",steps)==0);       // before everything
    CHECK(firstAtLeast(names,"zara",steps)==7);    // after everything = the list's length
    CHECK(firstAtLeast(names,"mano",steps)==4);    // the first of the two manos
    std::vector<std::string> none;
    CHECK(firstAtLeast(none,"chai",steps)==0);
}

TEST_CASE("bis finds biscuit and bisku, then stops at chai") {
    std::vector<std::string> names=searchTestNames();
    std::vector<int> ids=searchTestIds();
    NameSearch s=searchNames(names,ids,"bis");
    CHECK(s.catIds==std::vector<int>{2,8});
    CHECK(s.didYouMean=="");
}

TEST_CASE("caps and spaces around what was typed don't matter") {
    std::vector<std::string> names=searchTestNames();
    std::vector<int> ids=searchTestIds();
    CHECK(searchNames(names,ids,"  BIS ").catIds==std::vector<int>{2,8});
    CHECK(searchNames(names,ids,"Tom").catIds==std::vector<int>{3});
}

TEST_CASE("one letter finds every name starting with it, A to Z") {
    std::vector<std::string> names=searchTestNames();
    std::vector<int> ids=searchTestIds();
    CHECK(searchNames(names,ids,"m").catIds==std::vector<int>{1,9});   // both cats called mano
    CHECK(searchNames(names,ids,"g").catIds==std::vector<int>{5});
}

TEST_CASE("nothing found, with and without a did you mean") {
    std::vector<std::string> names=searchTestNames();
    std::vector<int> ids=searchTestIds();
    NameSearch s=searchNames(names,ids,"biskit");
    CHECK(s.catIds.empty());
    CHECK(s.didYouMean=="biscuit");   // 2 edits away. bisku is 2 away too, but biscuit comes first
    NameSearch far=searchNames(names,ids,"xyzzy");
    CHECK(far.catIds.empty());
    CHECK(far.didYouMean=="");        // nothing within 2 edits
    NameSearch after=searchNames(names,ids,"zzz");
    CHECK(after.catIds.empty());      // after the last name
    CHECK(after.didYouMean=="");
}

TEST_CASE("an empty list finds nothing") {
    std::vector<std::string> names;
    std::vector<int> ids;
    NameSearch s=searchNames(names,ids,"bis");
    CHECK(s.catIds.empty());
    CHECK(s.didYouMean=="");
    CHECK(s.steps.empty());
}

TEST_CASE("steps lists the names binary search looked at") {
    std::vector<std::string> names=searchTestNames();
    std::vector<int> ids=searchTestIds();
    NameSearch s=searchNames(names,ids,"tom");
    // 7 names: it looks at index 3 (ginger), then 5 (mano), then 6 (tom)
    CHECK(s.steps==std::vector<std::string>{"ginger","mano","tom"});
    CHECK(s.catIds==std::vector<int>{3});
}

TEST_CASE("an empty or all spaces search throws") {
    std::vector<std::string> names=searchTestNames();
    std::vector<int> ids=searchTestIds();
    CHECK_THROWS(searchNames(names,ids,""));
    CHECK_THROWS(searchNames(names,ids,"    "));
    std::vector<int> tooFew={1};
    CHECK_THROWS(searchNames(names,tooFew,"bis"));   // the two lists don't line up
}

TEST_CASE("1000 names: every name is found by its first three letters") {
    std::vector<std::string> names;
    std::vector<int> ids;
    for (int i=0; i<1000; i++) {
        std::string name="";
        name=name+(char)('a'+i/100)+(char)('a'+(i/10)%10)+(char)('a'+i%10)+"cat";
        names.push_back(name);   // aaacat, aabcat, ... already A to Z
        ids.push_back(i);
    }
    bool allFound=true;
    int mostSteps=0;
    for (int i=0; i<1000; i++) {
        NameSearch s=searchNames(names,ids,names[i].substr(0,3));
        if (s.catIds.size()!=1||s.catIds[0]!=i) {
            allFound=false;
        }
        if ((int)s.steps.size()>mostSteps) {
            mostSteps=(int)s.steps.size();
        }
    }
    CHECK(allFound);
    CHECK(mostSteps<=10);   // log2(1000) is about 10
}
