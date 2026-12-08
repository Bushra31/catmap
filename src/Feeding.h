#pragma once
#include <string>
#include <vector>
#include <stdexcept>
#include "dsa/MinHeap.h"
#include "dsa/RateLimiter.h"
#include "dsa/Queue.h"

// feedings, how hungry each cat is, photos of cats eating, and the activity feed.
// the lines it reads:
//   FEED|catId|userId|time                          someone fed a cat
//   FEEDPHOTO|photoId|catId|file|userId|time        a photo of it eating, file is in data/photos
//   REMOVE|feedphoto|photoId|userId|time            an admin took that photo down
//   RESTORE|feedphoto|photoId|userId|time           and put it back
//   CAT|catId|zoneId|name|photo|userId|time         a new cat, just for the activity feed
//   SIGHT|catId|zoneId|userId|time                  a sighting, just for the activity feed
// REMOVE and RESTORE lines with "cat" as the second field are the cat module's, not ours

// one thing that happened, for the activity feed. the server turns it into words with the cat's and place's names
struct FeedEvent {
    std::string kind;    // "registered", "seen" or "fed"
    int catId = 0;
    int zoneId = -1;     // -1 for a feeding, it has no place
    long long time = 0;
};

struct FeedPhoto {
    int id = 0;
    int catId = 0;
    std::string file;
    int userId = 0;
    long long time = 0;
    bool removed = false;
};

class Feeding {
public:
    static constexpr long long kGreenFor = 3 * 3600;    // fed under 3 hours ago = green, 3 fish
    static constexpr long long kOrangeFor = 6 * 3600;   // under 6 hours = orange, 2 fish. after that red, 1 fish
    static constexpr int kFeedsBeforeAsking = 3;        // the 4th feeding in a day asks "feed anyway?"
    static constexpr int kMaxFeeds = 5;                 // one person can log 5 feedings...
    static constexpr long long kFeedWindow = 600;       // ...in any 10 minutes
    static constexpr long long kPakistanOffset = 5 * 3600;  // "today" means a Pakistan day, UTC+5
    static constexpr int kFeedLength = 10;              // the activity feed shows the last 10 things

    Feeding() : limiter(kMaxFeeds, kFeedWindow), recentEvents(kFeedLength) {}

    bool apply(const std::vector<std::string>& f) {
        const std::string& type = f[0];
        if (type == "FEED") {
            need(f, 4);
            int catId = std::stoi(f[1]);
            int userId = std::stoi(f[2]);
            long long time = std::stoll(f[3]);
            if (userId < 0) throw std::runtime_error("bad user id " + f[2]);   // checked before anything changes
            CatFeeding& c = slot(catId);
            if (time > c.lastFed) c.lastFed = time;
            long long day = dayOf(time);
            if (day == c.countDay) c.countThatDay++;
            else { c.countDay = day; c.countThatDay = 1; }
            limiter.allow(userId, time);     // so feedings just before a restart still count
            recentEvents.push({ "fed", catId, -1, time });
            return true;
        }
        if (type == "FEEDPHOTO") {
            need(f, 6);
            FeedPhoto p;
            p.id = std::stoi(f[1]);
            p.catId = std::stoi(f[2]);
            p.file = f[3];
            p.userId = std::stoi(f[4]);
            p.time = std::stoll(f[5]);
            if (photo(p.id) != nullptr) throw std::runtime_error("feeding photo id already used: " + f[1]);
            photos.push_back(p);
            return true;
        }
        if ((type == "REMOVE" || type == "RESTORE") && f.size() >= 2 && f[1] == "feedphoto") {
            need(f, 5);
            FeedPhoto* p = findPhoto(std::stoi(f[2]));
            if (p == nullptr) throw std::runtime_error("no feeding photo " + f[2]);
            p->removed = (type == "REMOVE");
            return true;
        }
        if (type == "CAT") {
            need(f, 7);
            recentEvents.push({ "registered", std::stoi(f[1]), std::stoi(f[2]), std::stoll(f[6]) });
            return true;
        }
        if (type == "SIGHT") {
            need(f, 5);
            recentEvents.push({ "seen", std::stoi(f[1]), std::stoi(f[2]), std::stoll(f[4]) });
            return true;
        }
        return false;     // not one of ours
    }

    // ----- hunger -----
    long long lastFedAt(int catId) const {     // 0 means never fed
        return inRange(catId) ? cats[catId].lastFed : 0;
    }

    // "green", "orange" or "red", the same words the screens use for the fish
    std::string hunger(int catId, long long now) const {
        long long fed = lastFedAt(catId);
        if (fed == 0) return "red";            // nobody's logged feeding it yet
        long long since = now - fed;
        if (since < kGreenFor) return "green";
        if (since < kOrangeFor) return "orange";
        return "red";
    }

    // how many times this cat's been fed today, Pakistan time
    int feedsToday(int catId, long long now) const {
        if (!inRange(catId) || cats[catId].countDay != dayOf(now)) return 0;
        return cats[catId].countThatDay;
    }

    // true when this is the 4th or later feeding today, so the page asks "feed anyway?" first
    bool shouldAsk(int catId, long long now) const { return feedsToday(catId, now) >= kFeedsBeforeAsking; }

    // false once this person has logged 5 feedings in the last 10 minutes.
    // asking doesn't count as a feeding, only the FEED line does
    bool canFeed(int userId, long long now) { return limiter.wouldAllow(userId, now); }

    // the k hungriest of these cats, hungriest first. the one fed longest ago is hungriest,
    // so the heap's key is the last feeding time. building it is O(n), then each pop is O(log n),
    // which beats sorting all n cats when we only want a few
    std::vector<int> hungriest(const std::vector<int>& catIds, int k, std::vector<std::string>* steps = nullptr) const {
        std::vector<long long> keys;
        for (int id : catIds) keys.push_back(lastFedAt(id));
        MinHeap<int> heap;
        heap.buildFrom(catIds, keys);
        std::vector<int> out;
        while ((int)out.size() < k && !heap.empty()) out.push_back(heap.pop());
        if (steps != nullptr) {
            steps->push_back("min-heap built from " + std::to_string(catIds.size()) + " cats in O(n), keyed by last feeding time");
            steps->push_back("popped " + std::to_string(out.size()) + " times, O(log n) each, instead of sorting every cat");
        }
        return out;
    }

    // ----- activity feed -----
    std::vector<FeedEvent> recent() const { return recentEvents.newestFirst(); }

    // ----- photos of cats eating -----
    // newest first. removed ones are left in, with removed = true, so admins can put them back
    std::vector<FeedPhoto> photosFor(int catId) const {
        std::vector<FeedPhoto> out;
        for (int i = (int)photos.size() - 1; i >= 0; i--)
            if (photos[i].catId == catId) out.push_back(photos[i]);
        return out;
    }
    const FeedPhoto* photo(int id) const {
        for (const FeedPhoto& p : photos) if (p.id == id) return &p;
        return nullptr;
    }
    int nextPhotoId() const {
        int biggest = 0;
        for (const FeedPhoto& p : photos) if (p.id > biggest) biggest = p.id;
        return biggest + 1;
    }

private:
    struct CatFeeding {
        long long lastFed = 0;
        long long countDay = -1;     // which day countThatDay is for
        int countThatDay = 0;
    };
    std::vector<CatFeeding> cats;            // cats[catId], cat ids are small numbers
    std::vector<FeedPhoto> photos;           // in the order they were added
    RateLimiter limiter;                     // the 5-in-10-minutes rule, a linked queue per person
    CircularQueue<FeedEvent> recentEvents;   // the last 10 things that happened

    static long long dayOf(long long time) { return (time + kPakistanOffset) / 86400; }

    bool inRange(int catId) const { return catId >= 0 && catId < (int)cats.size(); }

    CatFeeding& slot(int catId) {
        if (catId < 0 || catId > 1000000) throw std::runtime_error("bad cat id " + std::to_string(catId));
        if (catId >= (int)cats.size()) cats.resize(catId + 1);
        return cats[catId];
    }

    FeedPhoto* findPhoto(int id) {
        for (FeedPhoto& p : photos) if (p.id == id) return &p;
        return nullptr;
    }

    // a line with the wrong number of fields gets refused before anything changes
    static void need(const std::vector<std::string>& f, size_t count) {
        if (f.size() != count)
            throw std::runtime_error(f[0] + " needs " + std::to_string(count - 1) + " fields");
    }
};
