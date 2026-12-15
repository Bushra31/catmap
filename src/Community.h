#pragma once
#include <string>
#include <vector>
#include <stdexcept>
#include "dsa/HashMap.h"

// traits: what people say a cat is like, such as friendly, shy or foodie. the lines it reads:
//   TRAITDEF|traitId|label|kind|care tip    the starting data defines a trait. kind is personality, habit or care
//   TRAIT|catId|traitId|userId|on or off    someone agrees a cat has that trait (on), or takes it back (off)
// tapping a trait on a cat's page writes an on, or an off if that person already agreed
//
// what holds it all:
//   a hash map from trait id to the trait
//   a hash map with keys like "42:1:7" (cat 42, trait 1, user 7), there while that person agrees
//   a hash map with keys like "42:1" (cat 42, trait 1), holding how many people agree

struct Trait {
    int id=0;
    std::string label;
    std::string kind;       // "personality", "habit" or "care"
    std::string careTip;    // shown under the trait's badge
};

// one trait the way one cat's page shows it
struct TraitView {
    Trait trait;
    int count=0;       // how many people agree this cat has it
    bool mine=false;   // whether the person looking is one of them
};

class Community {
private:
    HashMap<int,Trait> traits;              // trait id -> the trait
    std::vector<int> traitOrder;            // trait ids in the order they were defined
    HashMap<std::string,bool> agrees;       // "cat:trait:user" -> there while that person agrees
    HashMap<std::string,int> traitCounts;   // "cat:trait" -> how many people agree

    void need(std::vector<std::string> f,int count);
    std::string agreeKey(int catId,int traitId,int userId);
    std::string countKey(int catId,int traitId);

public:
    // reads one log line. true if it was one of ours
    bool apply(std::vector<std::string> f);

    bool isTrait(int traitId);
    int agreeCount(int catId,int traitId);
    bool doesAgree(int catId,int traitId,int userId);

    // every trait, in the order they were defined, for the add-a-cat form and the trait chips on the map
    std::vector<Trait> allTraits();

    // the traits someone tagged this cat with, in the order they were defined, with counts
    std::vector<TraitView> traitsFor(int catId,int userId);

    // the traits nobody has tagged this cat with yet, for "+ Add a trait"
    std::vector<Trait> otherTraits(int catId);

    // the line a tap on a trait should write: on, or off if that person already agrees
    std::string tapLine(int catId,int traitId,int userId);
};
