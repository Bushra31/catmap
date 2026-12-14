#pragma once
#include <string>
#include <vector>
#include <stdexcept>
#include "dsa/MinHeap.h"
#include "dsa/RateLimiter.h"
#include "dsa/Queue.h"

// feedings, how hungry each cat is, photos of cats eating, and the activity feed.
// the lines it reads:
//   FEED|catId|userId|time                         someone fed a cat
//   FEEDPHOTO|photoId|catId|file|userId|time       a photo of it eating, the file is in data/photos
//   REMOVE|feedphoto|photoId|userId|time           an admin took that photo down
//   RESTORE|feedphoto|photoId|userId|time          and put it back
//   CAT|catId|zoneId|name|photo|userId|time        a new cat, only for the activity feed
//   SIGHT|catId|zoneId|userId|time                 a sighting, only for the activity feed
// REMOVE and RESTORE lines with "cat" as the second field belong to the cats module, not this one

const long long GREEN_UNDER=3*3600;      // fed less than 3 hours ago = green, 3 fish
const long long ORANGE_UNDER=6*3600;     // less than 6 hours = orange, 2 fish. after that red, 1 fish
const int FEEDS_BEFORE_ASKING=3;           // the 4th feeding in a day asks "feed anyway?"
const int MAX_FEEDS=5;                     // one person can log 5 feedings...
const long long FEED_WINDOW=600;           // ...in any 10 minutes
const long long PAKISTAN_OFFSET=5*3600;  // "today" means a day in Pakistan, which is UTC+5
const int FEED_LENGTH=10;                  // the activity feed shows the last 10 things

// one thing that happened, for the activity feed.
// the server turns it into words with the cat's name and the place's name
struct FeedEvent {
    std::string kind;    // "registered", "seen" or "fed"
    int catId=0;
    int zoneId=-1;       // -1 for a feeding, it doesn't have a place
    long long time=0;
};

struct FeedPhoto {
    int id=0;
    int catId=0;
    std::string file;
    int userId=0;
    long long time=0;
    bool removed=false;
};

class Feeding {
private:
    struct CatFeeding {
        long long lastFed=0;
        long long countDay=-1;   // which day countThatDay is counting
        int countThatDay=0;
    };

    std::vector<CatFeeding> cats;           // cats[catId], cat ids are small numbers
    std::vector<FeedPhoto> photos;          // in the order they were added
    RateLimiter limiter;                    // the 5 in 10 minutes rule, a linked queue for each person
    CircularQueue<FeedEvent> recentEvents;  // the last 10 things that happened

    // which day a time falls on, counting days in Pakistan time
    long long dayOf(long long time) {
        return (time+PAKISTAN_OFFSET)/86400;
    }

    bool knownCat(int catId) {
        return catId>=0&&catId<(int)cats.size();
    }

    // the feeding record for a cat, making room for it if it's a new cat
    CatFeeding& recordFor(int catId) {
        if (catId<0||catId>1000000) {
            throw std::runtime_error("bad cat id "+std::to_string(catId));
        }
        if (catId>=(int)cats.size()) {
            cats.resize(catId+1);
        }
        return cats[catId];
    }

    FeedPhoto* findPhoto(int id) {
        for (int i=0; i<(int)photos.size(); i++) {
            if (photos[i].id==id) {
                return &photos[i];
            }
        }
        return nullptr;
    }

    void addEvent(std::string kind,int catId,int zoneId,long long time) {
        FeedEvent e;
        e.kind=kind;
        e.catId=catId;
        e.zoneId=zoneId;
        e.time=time;
        recentEvents.push(e);
    }

    // a line with the wrong number of fields gets refused before anything changes
    void need(std::vector<std::string> f,int count) {
        if ((int)f.size()!=count) {
            throw std::runtime_error(f[0]+" needs "+std::to_string(count-1)+" fields");
        }
    }

public:
    Feeding() : limiter(MAX_FEEDS,FEED_WINDOW),recentEvents(FEED_LENGTH) {
    }

    // reads one log line. true if it was one of ours
    bool apply(std::vector<std::string> f) {
        std::string type=f[0];

        if (type=="FEED") {
            need(f,4);
            int catId=std::stoi(f[1]);
            int userId=std::stoi(f[2]);
            long long time=std::stoll(f[3]);
            if (userId<0) {
                throw std::runtime_error("bad user id "+f[2]);   // checked before anything changes
            }
            CatFeeding& c=recordFor(catId);
            if (time>c.lastFed) {
                c.lastFed=time;
            }
            long long day=dayOf(time);
            if (day==c.countDay) {
                c.countThatDay++;
            }
            else {
                c.countDay=day;     // first feeding of a new day
                c.countThatDay=1;
            }
            limiter.allow(userId,time);   // so feedings from just before a restart still count
            addEvent("fed",catId,-1,time);
            return true;
        }

        if (type=="FEEDPHOTO") {
            need(f,6);
            FeedPhoto p;
            p.id=std::stoi(f[1]);
            p.catId=std::stoi(f[2]);
            p.file=f[3];
            p.userId=std::stoi(f[4]);
            p.time=std::stoll(f[5]);
            if (findPhoto(p.id)!=nullptr) {
                throw std::runtime_error("feeding photo id already used: "+f[1]);
            }
            photos.push_back(p);
            return true;
        }

        if (type=="REMOVE"||type=="RESTORE") {
            if (f.size()<2||f[1]!="feedphoto") {
                return false;       // a cat photo, the cats module handles those
            }
            need(f,5);
            FeedPhoto* p=findPhoto(std::stoi(f[2]));
            if (p==nullptr) {
                throw std::runtime_error("no feeding photo "+f[2]);
            }
            if (type=="REMOVE") {
                p->removed=true;
            }
            else {
                p->removed=false;
            }
            return true;
        }

        if (type=="CAT") {
            need(f,7);
            addEvent("registered",std::stoi(f[1]),std::stoi(f[2]),std::stoll(f[6]));
            return true;
        }

        if (type=="SIGHT") {
            need(f,5);
            addEvent("seen",std::stoi(f[1]),std::stoi(f[2]),std::stoll(f[4]));
            return true;
        }

        return false;   // not one of ours
    }

    // ----- hunger -----

    // 0 means never fed
    long long lastFedAt(int catId) {
        if (!knownCat(catId)) {
            return 0;
        }
        return cats[catId].lastFed;
    }

    // "green", "orange" or "red", the same words the screens use for the fish
    std::string hunger(int catId,long long now) {
        long long fed=lastFedAt(catId);
        if (fed==0) {
            return "red";   // nobody has logged feeding it yet
        }
        long long since=now-fed;
        if (since<GREEN_UNDER) {
            return "green";
        }
        if (since<ORANGE_UNDER) {
            return "orange";
        }
        return "red";
    }

    // how many times this cat's been fed today, in Pakistan time
    int feedsToday(int catId,long long now) {
        if (!knownCat(catId)) {
            return 0;
        }
        if (cats[catId].countDay!=dayOf(now)) {
            return 0;   // its count is from another day
        }
        return cats[catId].countThatDay;
    }

    // true when this would be the 4th feeding or more today, so the page asks "feed anyway?" first
    bool shouldAsk(int catId,long long now) {
        return feedsToday(catId,now)>=FEEDS_BEFORE_ASKING;
    }

    // false once this person has logged 5 feedings in the last 10 minutes.
    // asking doesn't count as a feeding, only the FEED line does
    bool canFeed(int userId,long long now) {
        return limiter.wouldAllow(userId,now);
    }

    // the k hungriest of these cats, hungriest first.
    // the cat fed longest ago is the hungriest, so the heap's key is the last feeding time
    // (never fed = 0 = hungriest of all). building the heap is O(n) and each pop is O(log n),
    // which beats sorting every cat when we only want the top few.
    // steps gets two lines for the under the hood panel
    std::vector<int> hungriest(std::vector<int> catIds,int k,std::vector<std::string>& steps) {
        std::vector<long long> keys;
        for (int i=0; i<(int)catIds.size(); i++) {
            keys.push_back(lastFedAt(catIds[i]));
        }
        MinHeap<int> heap;
        heap.buildFrom(catIds,keys);

        std::vector<int> answer;
        while ((int)answer.size()<k&&!heap.empty()) {
            answer.push_back(heap.pop());
        }
        steps.push_back("min-heap built from "+std::to_string(catIds.size())+" cats in O(n), keyed by last feeding time");
        steps.push_back("popped "+std::to_string(answer.size())+" times, O(log n) each, instead of sorting every cat");
        return answer;
    }

    // ----- activity feed -----

    std::vector<FeedEvent> recent() {
        return recentEvents.newestFirst();
    }

    // ----- photos of cats eating -----

    // newest first. the taken down ones are still in, with removed=true, so admins can put them back
    std::vector<FeedPhoto> photosFor(int catId) {
        std::vector<FeedPhoto> list;
        for (int i=(int)photos.size()-1; i>=0; i--) {
            if (photos[i].catId==catId) {
                list.push_back(photos[i]);
            }
        }
        return list;
    }

    // nullptr if there's no photo with that id
    FeedPhoto* photo(int id) {
        return findPhoto(id);
    }

    int nextPhotoId() {
        int biggest=0;
        for (int i=0; i<(int)photos.size(); i++) {
            if (photos[i].id>biggest) {
                biggest=photos[i].id;
            }
        }
        return biggest+1;
    }
};
