#include "doctest.h"
#include "Cats.h"
#include "Feeding.h"
#include <string>
#include <vector>

// place ids from the seed
const int CATS_FRESH=10;
const int CATS_VC=11;
const int CATS_AMNA=13;
const long long CATS_T0=1795392000;   // some time to start from

void catsTestAdd(Cats& c,int id,int zone,std::string name,int user,long long time) {
    c.apply({"CAT",std::to_string(id),std::to_string(zone),name,"cat-"+std::to_string(id)+".jpg",std::to_string(user),std::to_string(time)});
}

void catsTestSee(Cats& c,int id,int zone,int user,long long time) {
    c.apply({"SIGHT",std::to_string(id),std::to_string(zone),std::to_string(user),std::to_string(time)});
}

// the kinds on a cat's timeline, newest first, like {"seen","registered"}
std::vector<std::string> catsTestKinds(Cats& c,int id) {
    std::vector<TimelineEntry> t=c.timeline(id,100);
    std::vector<std::string> kinds;
    for (int i=0; i<(int)t.size(); i++) {
        kinds.push_back(t[i].kind);
    }
    return kinds;
}

TEST_CASE("registering a cat") {
    Cats c;
    CHECK(c.count()==0);
    CHECK(c.nextCatId()==1);
    catsTestAdd(c,1,CATS_FRESH,"Biscuit",7,CATS_T0);
    CHECK(c.exists(1));
    CHECK_FALSE(c.exists(2));
    CHECK(c.count()==1);
    CHECK(c.nextCatId()==2);
    Cat* cat=c.find(1);
    REQUIRE(cat!=nullptr);
    CHECK(cat->name=="Biscuit");
    CHECK(cat->photo=="cat-1.jpg");
    CHECK(cat->zoneId==CATS_FRESH);
    CHECK(cat->addedBy==7);
    CHECK(cat->addedAt==CATS_T0);
    CHECK(cat->lastSeen==CATS_T0);
    CHECK(cat->sightings==0);
    CHECK(c.catsAt(CATS_FRESH)==std::vector<int>{1});
    std::vector<TimelineEntry> t=c.timeline(1,10);
    REQUIRE(t.size()==1);
    CHECK(t[0].kind=="registered");
    CHECK(t[0].zoneId==CATS_FRESH);
    CHECK(t[0].userId==7);
    CHECK(c.find(2)==nullptr);
}

TEST_CASE("a cat with no photo") {
    Cats c;
    c.apply({"CAT","1",std::to_string(CATS_VC),"Chai","","3",std::to_string(CATS_T0)});
    CHECK(c.find(1)->photo=="");
}

TEST_CASE("a sighting moves the cat to the new place") {
    Cats c;
    catsTestAdd(c,1,CATS_FRESH,"Biscuit",7,CATS_T0);
    catsTestSee(c,1,CATS_VC,8,CATS_T0+600);
    CHECK(c.catsAt(CATS_FRESH).empty());
    CHECK(c.catsAt(CATS_VC)==std::vector<int>{1});
    Cat* cat=c.find(1);
    CHECK(cat->zoneId==CATS_VC);
    CHECK(cat->lastSeen==CATS_T0+600);
    CHECK(cat->sightings==1);
    std::vector<TimelineEntry> t=c.timeline(1,10);
    REQUIRE(t.size()==2);
    CHECK(t[0].kind=="seen");
    CHECK(t[0].zoneId==CATS_VC);
    CHECK(t[0].userId==8);
    CHECK(t[1].kind=="registered");
}

TEST_CASE("cats at the same place, the one that got there last first") {
    Cats c;
    catsTestAdd(c,1,CATS_FRESH,"Biscuit",1,CATS_T0);
    catsTestAdd(c,2,CATS_FRESH,"Chai",1,CATS_T0+60);
    catsTestAdd(c,3,CATS_VC,"Mano",1,CATS_T0+120);
    CHECK(c.catsAt(CATS_FRESH)==std::vector<int>{2,1});
    catsTestSee(c,3,CATS_FRESH,1,CATS_T0+180);
    CHECK(c.catsAt(CATS_FRESH)==std::vector<int>{3,2,1});
    CHECK(c.catsAt(CATS_VC).empty());
    catsTestSee(c,2,CATS_AMNA,1,CATS_T0+240);   // from the middle of the list
    CHECK(c.catsAt(CATS_FRESH)==std::vector<int>{3,1});
    CHECK(c.catsAt(CATS_AMNA)==std::vector<int>{2});
    CHECK(c.catsAt(99).empty());   // nobody's been seen there
}

TEST_CASE("seen again at the same place, nothing moves") {
    Cats c;
    catsTestAdd(c,1,CATS_FRESH,"Biscuit",1,CATS_T0);
    catsTestAdd(c,2,CATS_FRESH,"Chai",1,CATS_T0+60);
    catsTestSee(c,1,CATS_FRESH,1,CATS_T0+120);
    CHECK(c.catsAt(CATS_FRESH)==std::vector<int>{2,1});
    CHECK(c.find(1)->sightings==1);
    CHECK(c.find(1)->lastSeen==CATS_T0+120);
}

TEST_CASE("an older sighting goes in the right spot and doesn't move the cat") {
    Cats c;
    catsTestAdd(c,1,CATS_FRESH,"Biscuit",1,CATS_T0);
    catsTestSee(c,1,CATS_VC,1,CATS_T0+1000);
    catsTestSee(c,1,CATS_AMNA,1,CATS_T0+500);   // happened before the one at VC
    CHECK(c.find(1)->zoneId==CATS_VC);           // still where it was seen last
    CHECK(c.find(1)->lastSeen==CATS_T0+1000);
    CHECK(c.find(1)->sightings==2);
    CHECK(c.catsAt(CATS_AMNA).empty());
    std::vector<TimelineEntry> t=c.timeline(1,10);
    REQUIRE(t.size()==3);
    CHECK(t[0].zoneId==CATS_VC);
    CHECK(t[1].zoneId==CATS_AMNA);   // walked back past the newer one
    CHECK(t[2].kind=="registered");
}

TEST_CASE("feedings go on the cat's timeline") {
    Cats c;
    catsTestAdd(c,1,CATS_FRESH,"Biscuit",1,CATS_T0);
    CHECK(c.apply({"FEED","1","4",std::to_string(CATS_T0+300)}));
    catsTestSee(c,1,CATS_VC,2,CATS_T0+600);
    CHECK(catsTestKinds(c,1)==std::vector<std::string>{"seen","fed","registered"});
    std::vector<TimelineEntry> t=c.timeline(1,10);
    CHECK(t[1].zoneId==-1);   // a feeding has no place
    CHECK(t[1].userId==4);
    CHECK(c.find(1)->zoneId==CATS_VC);   // and doesn't move the cat
}

TEST_CASE("a feeding for a cat nobody registered isn't ours") {
    Cats c;
    CHECK_FALSE(c.apply({"FEED","42","4",std::to_string(CATS_T0)}));
    CHECK(c.count()==0);
}

TEST_CASE("timeline with a limit gives the newest ones") {
    Cats c;
    catsTestAdd(c,1,CATS_FRESH,"Biscuit",1,CATS_T0);
    for (int i=1; i<=5; i++) {
        catsTestSee(c,1,CATS_VC,1,CATS_T0+i*60);
    }
    std::vector<TimelineEntry> t=c.timeline(1,3);
    REQUIRE(t.size()==3);
    CHECK(t[0].time==CATS_T0+300);
    CHECK(t[2].time==CATS_T0+180);
    CHECK(c.timeline(1,0).empty());
    CHECK(c.timeline(1,100).size()==6);
    CHECK(c.timeline(9,10).empty());   // no such cat
}

TEST_CASE("bad lines are refused and change nothing") {
    Cats c;
    catsTestAdd(c,1,CATS_FRESH,"Biscuit",1,CATS_T0);
    std::string t=std::to_string(CATS_T0+60);
    CHECK_THROWS(c.apply({"CAT","1","11","Again","","1",t}));       // id already used
    CHECK_THROWS(c.apply({"CAT","0","11","Zero","","1",t}));        // ids start at 1
    CHECK_THROWS(c.apply({"CAT","2","-1","Lost","","1",t}));        // no such place
    CHECK_THROWS(c.apply({"CAT","2","11","","","1",t}));            // no name
    CHECK_THROWS(c.apply({"CAT","2","11","Chai","","1"}));          // a field missing
    CHECK_THROWS(c.apply({"CAT","two","11","Chai","","1",t}));      // not a number
    CHECK_THROWS(c.apply({"SIGHT","5","11","1",t}));                // no cat 5
    CHECK_THROWS(c.apply({"SIGHT","1","-3","1",t}));                // no such place
    CHECK_THROWS(c.apply({"SIGHT","1","11","1"}));                  // a field missing
    CHECK_THROWS(c.apply({"FEED","1","-1",t}));                     // bad user
    CHECK_THROWS(c.apply({"FEED","1","1"}));                        // a field missing
    CHECK(c.count()==1);
    CHECK(c.nextCatId()==2);
    CHECK(c.find(1)->zoneId==CATS_FRESH);
    CHECK(c.find(1)->sightings==0);
    CHECK(c.timeline(1,10).size()==1);
}

TEST_CASE("an admin takes a cat's photo down and puts it back") {
    Cats c;
    catsTestAdd(c,1,CATS_FRESH,"Biscuit",1,CATS_T0);
    catsTestAdd(c,2,CATS_FRESH,"Chai",1,CATS_T0);
    CHECK(c.shownPhoto(1)=="cat-1.jpg");
    CHECK(c.apply({"REMOVE","cat","1","9",std::to_string(CATS_T0+60)}));
    CHECK(c.shownPhoto(1)=="");
    CHECK(c.find(1)->photoRemoved);
    CHECK(c.find(1)->photo=="cat-1.jpg");   // the file is still known, just not shown
    CHECK(c.shownPhoto(2)=="cat-2.jpg");     // the other cat isn't touched
    CHECK(c.apply({"RESTORE","cat","1","9",std::to_string(CATS_T0+120)}));
    CHECK(c.shownPhoto(1)=="cat-1.jpg");
    CHECK(c.timeline(1,10).size()==1);       // taking a photo down isn't on the public page
    CHECK(c.shownPhoto(5)=="");               // no such cat
}

TEST_CASE("photo lines that are wrong or not ours") {
    Cats c;
    catsTestAdd(c,1,CATS_FRESH,"Biscuit",1,CATS_T0);
    std::string t=std::to_string(CATS_T0);
    CHECK_FALSE(c.apply({"REMOVE","feedphoto","1","9",t}));   // the feeding module's
    CHECK_FALSE(c.apply({"RESTORE","feedphoto","1","9",t}));
    CHECK_THROWS(c.apply({"REMOVE","cat","5","9",t}));        // no cat 5
    CHECK_THROWS(c.apply({"REMOVE","cat","1","9"}));          // a field missing
    CHECK_FALSE(c.find(1)->photoRemoved);
}

TEST_CASE("lines for other modules aren't ours") {
    Cats c;
    CHECK_FALSE(c.apply({"ZONE","10","2","Fresh"}));
    CHECK_FALSE(c.apply({"USER","1","ali","abc","1795392000"}));
    CHECK_FALSE(c.apply({"FEEDPHOTO","1","1","p.jpg","1","1795392000"}));
}

TEST_CASE("catsAZ gives the cats A to Z") {
    Cats c;
    catsTestAdd(c,1,CATS_FRESH,"Mano",1,CATS_T0);
    catsTestAdd(c,2,CATS_FRESH,"Biscuit",1,CATS_T0);
    catsTestAdd(c,3,CATS_VC,"Tom",1,CATS_T0);
    catsTestAdd(c,4,CATS_VC,"Chai",1,CATS_T0);
    catsTestAdd(c,5,CATS_AMNA,"Ginger",1,CATS_T0);
    CHECK(c.catsAZ()==std::vector<int>{2,4,5,1,3});
    CHECK(c.namesAZ()==std::vector<std::string>{"biscuit","chai","ginger","mano","tom"});
    catsTestSee(c,1,CATS_AMNA,1,CATS_T0+60);   // moving doesn't change the names
    CHECK(c.catsAZ()==std::vector<int>{2,4,5,1,3});
}

TEST_CASE("caps don't change where a name sorts") {
    Cats c;
    catsTestAdd(c,1,CATS_FRESH,"chai",1,CATS_T0);
    catsTestAdd(c,2,CATS_FRESH,"BISCUIT",1,CATS_T0);
    catsTestAdd(c,3,CATS_FRESH,"Apple",1,CATS_T0);
    CHECK(c.namesAZ()==std::vector<std::string>{"apple","biscuit","chai"});
    CHECK(c.catsAZ()==std::vector<int>{3,2,1});
    CHECK(c.find(2)->name=="BISCUIT");   // the page still shows it the way it was typed
}

TEST_CASE("two cats with the same name") {
    Cats c;
    catsTestAdd(c,1,CATS_FRESH,"Biscuit",1,CATS_T0);
    catsTestAdd(c,2,CATS_FRESH,"Chai",1,CATS_T0);
    catsTestAdd(c,3,CATS_VC,"biscuit",1,CATS_T0);
    CHECK(c.withName("Biscuit")==std::vector<int>{1,3});   // oldest first
    CHECK(c.withName("BISCUIT")==std::vector<int>{1,3});
    CHECK(c.withName("chai")==std::vector<int>{2});
    CHECK(c.withName("tom").empty());
    CHECK(c.catsAZ()==std::vector<int>{1,3,2});
}

TEST_CASE("no cats yet") {
    Cats c;
    CHECK(c.catsAZ().empty());
    CHECK(c.namesAZ().empty());
    CHECK(c.withName("Biscuit").empty());
}

TEST_CASE("a refused line doesn't end up in catsAZ") {
    Cats c;
    catsTestAdd(c,1,CATS_FRESH,"Biscuit",1,CATS_T0);
    CHECK_THROWS(c.apply({"CAT","1","11","Again","","1",std::to_string(CATS_T0)}));
    CHECK(c.namesAZ()==std::vector<std::string>{"biscuit"});
}

TEST_CASE("cat ids only go up") {
    Cats c;
    catsTestAdd(c,5,CATS_FRESH,"Biscuit",1,CATS_T0);
    catsTestAdd(c,2,CATS_FRESH,"Chai",1,CATS_T0);
    CHECK(c.nextCatId()==6);
}

TEST_CASE("cleaning and checking names") {
    Cats c;
    CHECK(c.cleanName("  Biscuit  ")=="Biscuit");
    CHECK(c.cleanName("Mr Whiskers")=="Mr Whiskers");
    CHECK(c.cleanName("    ")=="");
    CHECK(c.isValidName("Biscuit"));
    CHECK(c.isValidName("Mr Whiskers"));
    CHECK(c.isValidName("O'Malley"));
    CHECK(c.isValidName("cat-2"));
    CHECK(c.isValidName("12345678901234567890"));         // 20 characters
    CHECK_FALSE(c.isValidName("123456789012345678901"));  // 21
    CHECK_FALSE(c.isValidName(""));
    CHECK_FALSE(c.isValidName(" Biscuit"));
    CHECK_FALSE(c.isValidName("Bis|cuit"));   // would break the log line
    CHECK_FALSE(c.isValidName("<b>cat</b>"));   // would break the page
}

TEST_CASE("the cats and feeding modules read the same lines") {
    // the same thing Store does: every line goes to both
    Cats c;
    Feeding f;
    std::vector<std::vector<std::string>> lines={
        {"CAT","1","10","Biscuit","","7",std::to_string(CATS_T0)},
        {"SIGHT","1","11","8",std::to_string(CATS_T0+60)},
        {"FEED","1","8",std::to_string(CATS_T0+120)}
    };
    for (int i=0; i<(int)lines.size(); i++) {
        CHECK(c.apply(lines[i]));
        CHECK(f.apply(lines[i]));
    }
    CHECK(catsTestKinds(c,1)==std::vector<std::string>{"fed","seen","registered"});
    std::vector<FeedEvent> feed=f.recent();
    REQUIRE(feed.size()==3);
    CHECK(feed[0].kind=="fed");
    CHECK(feed[1].kind=="seen");
    CHECK(feed[2].kind=="registered");
    CHECK(f.lastFedAt(1)==CATS_T0+120);
}

TEST_CASE("1000 cats moving around the places") {
    Cats c;
    for (int id=1; id<=1000; id++) {
        catsTestAdd(c,id,10+id%17,"cat"+std::to_string(id),1,CATS_T0+id);
    }
    for (int id=1; id<=1000; id++) {
        catsTestSee(c,id,10+(id*7)%17,1,CATS_T0+2000+id);
    }
    CHECK(c.count()==1000);
    int total=0;
    for (int zone=10; zone<=26; zone++) {
        std::vector<int> here=c.catsAt(zone);
        for (int i=0; i<(int)here.size(); i++) {
            CHECK(c.find(here[i])->zoneId==zone);   // every cat is on its own place's list
        }
        total=total+(int)here.size();
    }
    CHECK(total==1000);   // and on no other list
    std::vector<std::string> names=c.namesAZ();
    REQUIRE(names.size()==1000);
    bool sorted=true;
    for (int i=1; i<(int)names.size(); i++) {
        if (names[i-1]>names[i]) {
            sorted=false;
        }
    }
    CHECK(sorted);
    CHECK(c.catsAZ().size()==1000);
}
