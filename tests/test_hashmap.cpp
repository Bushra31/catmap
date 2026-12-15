#include "doctest.h"
#include "dsa/HashMap.h"
#include "dsa/LinkedList.h"
#include <string>
#include <vector>

// true if value is somewhere in list, with a plain loop
bool hashTestListHas(std::vector<std::string> list,std::string value) {
    for (int i=0; i<(int)list.size(); i++) {
        if (list[i]==value) {
            return true;
        }
    }
    return false;
}

TEST_CASE("put and get with names as keys") {
    HashMap<std::string,int> catIds;
    CHECK(catIds.empty());
    catIds.put("biscuit",2);
    catIds.put("chai",4);
    catIds.put("mano",9);
    CHECK(catIds.size()==3);
    CHECK(catIds.get("chai")==4);
    CHECK(catIds.get("biscuit")==2);
    CHECK(catIds.contains("mano"));
    CHECK_FALSE(catIds.contains("tom"));
    CHECK_FALSE(catIds.contains("Chai"));   // keys are exact, caps count
}

TEST_CASE("putting a key that's already in changes its value") {
    HashMap<std::string,int> m;
    m.put("biscuit",2);
    m.put("biscuit",7);
    CHECK(m.size()==1);
    CHECK(m.get("biscuit")==7);
}

TEST_CASE("cat ids as keys, negative ones too") {
    HashMap<int,std::string> names;
    names.put(1,"Biscuit");
    names.put(42,"Chai");
    names.put(0,"Mano");
    names.put(-3,"Tom");
    CHECK(names.get(1)=="Biscuit");
    CHECK(names.get(42)=="Chai");
    CHECK(names.get(0)=="Mano");
    CHECK(names.get(-3)=="Tom");
    CHECK_FALSE(names.contains(3));
}

TEST_CASE("keys in the same bucket share a chain") {
    HashMap<int,std::string> m;   // 8 buckets, and 1, 9 and 17 all have %8 = 1
    m.put(1,"a");
    m.put(9,"b");
    m.put(17,"c");
    CHECK(m.bucketCount()==8);
    CHECK(m.longestChain()==3);
    CHECK(m.get(1)=="a");
    CHECK(m.get(9)=="b");
    CHECK(m.get(17)=="c");
}

TEST_CASE("removing from the middle, the end and the front of a chain") {
    HashMap<int,std::string> m;
    m.put(1,"a");
    m.put(9,"b");
    m.put(17,"c");
    m.put(25,"d");   // new keys go at the front, so bucket 1 is 25 -> 17 -> 9 -> 1
    m.put(2,"in another bucket");
    CHECK(m.remove(17));   // the middle
    CHECK(m.get(25)=="d");
    CHECK(m.get(9)=="b");
    CHECK(m.get(1)=="a");
    CHECK(m.remove(1));    // the end
    CHECK(m.get(9)=="b");
    CHECK(m.remove(25));   // the front
    CHECK(m.get(9)=="b");
    CHECK(m.remove(9));    // the last one left in bucket 1
    CHECK_FALSE(m.remove(9));
    CHECK_FALSE(m.contains(17));
    CHECK(m.size()==1);
    CHECK(m.get(2)=="in another bucket");
}

TEST_CASE("it doubles its buckets once the load factor goes past 0.75") {
    HashMap<int,int> m;
    for (int i=0; i<6; i++) {
        m.put(i,i*10);
    }
    CHECK(m.bucketCount()==8);    // 6/8 = 0.75, not past it yet
    m.put(6,60);
    CHECK(m.bucketCount()==16);   // 7/8 = 0.875, so it grew
    for (int i=7; i<12; i++) {
        m.put(i,i*10);
    }
    CHECK(m.bucketCount()==16);   // 12/16 = 0.75
    m.put(12,120);
    CHECK(m.bucketCount()==32);
    for (int i=0; i<=12; i++) {
        CHECK(m.get(i)==i*10);    // every key still found in its new bucket
    }
    CHECK(m.loadFactor()<=MAX_LOAD);
}

TEST_CASE("keys that collided get split up when it grows") {
    HashMap<int,int> m;
    m.put(1,1);
    m.put(9,9);
    m.put(17,17);    // all three in bucket 1 of 8
    CHECK(m.longestChain()==3);
    m.put(2,2);
    m.put(3,3);
    m.put(4,4);
    m.put(5,5);      // the 7th key, so now there are 16 buckets
    CHECK(m.bucketCount()==16);
    CHECK(m.longestChain()==2);   // 1 and 17 still share bucket 1, but 9 has bucket 9 to itself
    CHECK(m.get(9)==9);
    CHECK(m.get(17)==17);
}

TEST_CASE("find gives a pointer for changing a value in place") {
    HashMap<std::string,int> sightings;
    sightings.put("biscuit",0);
    int* n=sightings.find("biscuit");
    *n=*n+1;
    CHECK(sightings.get("biscuit")==1);
    CHECK(sightings.find("tom")==nullptr);
    for (int i=0; i<100; i++) {
        sightings.put("cat"+std::to_string(i),i);   // makes it grow a few times
    }
    CHECK(sightings.bucketCount()>8);
    *n=5;            // the node didn't move, so the pointer still works
    CHECK(sightings.get("biscuit")==5);
}

TEST_CASE("keys gives back every key once") {
    HashMap<std::string,int> m;
    m.put("biscuit",2);
    m.put("chai",4);
    m.put("mano",9);
    m.put("tom",11);
    m.put("ginger",12);
    std::vector<std::string> list=m.keys();
    CHECK(list.size()==5);
    CHECK(hashTestListHas(list,"biscuit"));
    CHECK(hashTestListHas(list,"chai"));
    CHECK(hashTestListHas(list,"mano"));
    CHECK(hashTestListHas(list,"tom"));
    CHECK(hashTestListHas(list,"ginger"));
    HashMap<std::string,int> empty;
    CHECK(empty.keys().empty());
}

TEST_CASE("a copy has its own nodes") {
    HashMap<std::string,int> a;
    a.put("biscuit",2);
    a.put("chai",4);
    HashMap<std::string,int> b(a);   // deep copy
    b.put("chai",40);
    b.put("mano",9);
    b.remove("biscuit");
    CHECK(a.size()==2);              // changing b didn't touch a
    CHECK(a.get("chai")==4);
    CHECK(a.contains("biscuit"));
    CHECK_FALSE(a.contains("mano"));
    CHECK(b.size()==2);
    CHECK(b.get("chai")==40);
    for (int i=0; i<50; i++) {
        a.put("cat"+std::to_string(i),i);
    }
    HashMap<std::string,int> c(a);   // a copy of a map that has grown
    CHECK(c.bucketCount()==a.bucketCount());
    CHECK(c.size()==52);
    for (int i=0; i<50; i++) {
        CHECK(c.get("cat"+std::to_string(i))==i);
    }
}

TEST_CASE("= copies too") {
    HashMap<int,std::string> a;
    a.put(1,"Biscuit");
    a.put(2,"Chai");
    HashMap<int,std::string> b;
    for (int i=0; i<20; i++) {
        b.put(100+i,"old");          // b has grown, and all of this goes
    }
    b=a;
    CHECK(b.size()==2);
    CHECK(b.bucketCount()==8);
    CHECK(b.get(2)=="Chai");
    CHECK_FALSE(b.contains(100));
    b.put(3,"Mano");
    CHECK_FALSE(a.contains(3));
    HashMap<int,std::string>& sameMap=b;
    b=sameMap;                       // b=b, through a reference so the compiler doesn't complain
    CHECK(b.size()==3);
    CHECK(b.get(1)=="Biscuit");
    HashMap<int,std::string> empty;
    b=empty;
    CHECK(b.empty());
    b.put(7,"Tom");                  // still works after being emptied like that
    CHECK(b.get(7)=="Tom");
}

TEST_CASE("each cat's timeline can live in the map") {
    HashMap<int,LinkedList<std::string>> timelines;
    LinkedList<std::string> biscuit;
    biscuit.insertStart("registered");
    timelines.put(2,biscuit);        // the map keeps its own copy of the list
    timelines.find(2)->insertStart("fed");
    CHECK(timelines.find(2)->size()==2);
    CHECK(biscuit.size()==1);
    HashMap<int,LinkedList<std::string>> copy(timelines);
    copy.find(2)->insertStart("seen at Fresh");
    CHECK(timelines.find(2)->size()==2);
    CHECK(copy.find(2)->front()=="seen at Fresh");
}

TEST_CASE("keys that aren't in") {
    HashMap<std::string,int> m;
    CHECK_THROWS(m.get("tom"));
    CHECK_FALSE(m.remove("tom"));
    CHECK(m.find("tom")==nullptr);
    CHECK(m.longestChain()==0);
    m.put("tom",1);
    CHECK_THROWS(m.get("to"));
}

TEST_CASE("clear empties it and it still works after") {
    HashMap<int,int> m;
    for (int i=0; i<100; i++) {
        m.put(i,i);
    }
    m.clear();
    CHECK(m.empty());
    CHECK(m.bucketCount()==8);
    CHECK_FALSE(m.contains(5));
    m.put(5,50);
    CHECK(m.get(5)==50);
    CHECK(m.size()==1);
}

TEST_CASE("10000 keys and the chains stay short") {
    HashMap<std::string,int> m;
    for (int i=0; i<10000; i++) {
        m.put("cat"+std::to_string(i),i);
    }
    CHECK(m.size()==10000);
    CHECK(m.loadFactor()<=MAX_LOAD);
    CHECK(m.longestChain()<=8);   // it's 5 when we tried it, so the hash spreads them out well
    for (int i=0; i<10000; i++) {
        CHECK(m.get("cat"+std::to_string(i))==i);
    }
    for (int i=0; i<10000; i=i+2) {
        CHECK(m.remove("cat"+std::to_string(i)));
    }
    CHECK(m.size()==5000);
    for (int i=0; i<10000; i++) {
        CHECK(m.contains("cat"+std::to_string(i))==(i%2==1));
    }
}
