#pragma once
#include <string>
#include <vector>
#include <stdexcept>
#include "dsa/LinkedList.h"
#include "dsa/HashMap.h"
#include "dsa/BST.h"

// the cats. the lines it reads:
//   CAT|catId|zoneId|name|photo|userId|time   someone registered a new cat where they saw it.
//                                             photo is a file in data/photos, or empty
//   SIGHT|catId|zoneId|userId|time            someone saw a cat somewhere
//   FEED|catId|userId|time                    the feeding module owns these, we just put them on the cat's page
//   REMOVE|cat|catId|userId|time              an admin took a cat's photo down
//   RESTORE|cat|catId|userId|time             and put it back
// REMOVE and RESTORE lines with "feedphoto" as the second field belong to the feeding module
//
// what holds it all:
//   a hash map from cat id to the cat, so a cat's page finds its cat in about O(1)
//   a BST from the name in lowercase to the cat id. an in-order walk gives every cat A to Z for the search
//   a hash map from place id to a linked list of the cats last seen there, for the dots on the map
//   each cat's timeline is a linked list too, newest first

const int MAX_CAT_NAME=20;

// one thing on a cat's page
struct TimelineEntry {
    std::string kind;   // "registered", "seen" or "fed"
    int zoneId=-1;      // -1 for a feeding, it doesn't have a place
    int userId=0;
    long long time=0;
};

struct Cat {
    int id=0;
    std::string name;
    std::string photo;         // a file in data/photos, or "" if there's no photo
    bool photoRemoved=false;   // an admin took it down, so the pages don't show it
    int zoneId=-1;             // where it was last seen
    long long lastSeen=0;
    int addedBy=0;             // the user who registered it
    long long addedAt=0;
    int sightings=0;
    LinkedList<TimelineEntry> timeline;   // newest first
};

class Cats {
private:
    HashMap<int,Cat> cats;                 // cat id -> the cat
    HashMap<int,LinkedList<int>> byZone;   // place id -> ids of the cats last seen there
    BST<std::string,int> byName;           // name in lowercase -> cat id. two cats can share a name
    int biggestId=0;

    void need(std::vector<std::string> f,int count);
    std::string lowerCase(std::string s);
    Cat* mustFind(int catId);
    void addToTimeline(Cat* cat,std::string kind,int zoneId,int userId,long long time);
    void moveToZone(Cat* cat,int newZone);

public:
    // reads one log line. true if it was one of ours
    bool apply(std::vector<std::string> f);

    // the cat with this id, or nullptr. only for reading, every change goes through a log line
    Cat* find(int catId);
    bool exists(int catId);
    int count();
    int nextCatId();

    // the photo the pages should show, or "" if there isn't one or an admin took it down
    std::string shownPhoto(int catId);

    // ids of the cats last seen at this place, the one that got there last first
    std::vector<int> catsAt(int zoneId);

    // every cat id, A to Z by name. cats with the same name come oldest first
    std::vector<int> catsAZ();

    // the names in lowercase, in the same order as catsAZ, so the search can binary search them
    std::vector<std::string> namesAZ();

    // ids of every cat with this name, ignoring caps, oldest first
    std::vector<int> withName(std::string name);

    // the newest things on a cat's page, at most max of them
    std::vector<TimelineEntry> timeline(int catId,int max);

    // for the register form, same rules as nicknames
    std::string cleanName(std::string typed);
    bool isValidName(std::string name);
};
