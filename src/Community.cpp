#include "Community.h"

// the rules for the two merge sorts below. a function says whether a comes before b
bool moreAgreedFirst(TraitView a,TraitView b) {
    return a.count>b.count;
}

bool smallerCatIdFirst(int a,int b) {
    return a<b;
}

// a line with the wrong number of fields gets refused before anything changes
void Community::need(std::vector<std::string> f,int count) {
    if ((int)f.size()!=count) {
        throw std::runtime_error(f[0]+" needs "+std::to_string(count-1)+" fields");
    }
}

// "42:1:7" for cat 42, trait 1, user 7
std::string Community::agreeKey(int catId,int traitId,int userId) {
    return std::to_string(catId)+":"+std::to_string(traitId)+":"+std::to_string(userId);
}

// "42:1" for cat 42, trait 1
std::string Community::countKey(int catId,int traitId) {
    return std::to_string(catId)+":"+std::to_string(traitId);
}

// every check comes before any change
bool Community::apply(std::vector<std::string> f) {
    std::string type=f[0];

    if (type=="TRAITDEF") {
        need(f,5);
        Trait t;
        t.id=std::stoi(f[1]);
        t.label=f[2];
        t.kind=f[3];
        t.careTip=f[4];
        if (t.id<=0) {
            throw std::runtime_error("bad trait id "+f[1]);
        }
        if (traits.contains(t.id)) {
            throw std::runtime_error("trait id already used: "+f[1]);
        }
        if (t.label=="") {
            throw std::runtime_error("a trait needs a label");
        }
        if (t.kind!="personality"&&t.kind!="habit"&&t.kind!="care") {
            throw std::runtime_error("a trait's kind is personality, habit or care, not "+f[3]);
        }
        traits.put(t.id,t);
        traitOrder.push_back(t.id);
        return true;
    }

    if (type=="TRAIT") {
        need(f,5);
        int catId=std::stoi(f[1]);
        int traitId=std::stoi(f[2]);
        int userId=std::stoi(f[3]);
        std::string onOff=f[4];
        if (catId<=0) {
            throw std::runtime_error("bad cat id "+f[1]);
        }
        if (userId<0) {
            throw std::runtime_error("bad user id "+f[3]);
        }
        if (!isTrait(traitId)) {
            throw std::runtime_error("no trait "+f[2]);
        }
        if (onOff!="on"&&onOff!="off") {
            throw std::runtime_error("TRAIT needs on or off");
        }
        std::string key=agreeKey(catId,traitId,userId);
        if (onOff=="on") {
            if (agrees.contains(key)) {
                return true;   // they already agree, so nothing changes
            }
            agrees.put(key,true);
            int count=agreeCount(catId,traitId)+1;
            traitCounts.put(countKey(catId,traitId),count);
            if (count==1) {
                // the first person to tag this cat with it, so the cat joins the trait's list
                LinkedList<int>* cats=taggedCats.find(traitId);
                if (cats==nullptr) {
                    taggedCats.put(traitId,LinkedList<int>());
                    cats=taggedCats.find(traitId);
                }
                cats->insertEnd(catId);
            }
        }
        else {
            if (!agrees.contains(key)) {
                return true;   // nothing to take back
            }
            agrees.remove(key);
            int count=agreeCount(catId,traitId)-1;
            if (count==0) {
                traitCounts.remove(countKey(catId,traitId));   // nobody agrees any more,
                taggedCats.find(traitId)->remove(catId);       // so the cat leaves the trait's list
            }
            else {
                traitCounts.put(countKey(catId,traitId),count);
            }
        }
        return true;
    }

    return false;   // not one of ours
}

bool Community::isTrait(int traitId) {
    return traits.contains(traitId);
}

int Community::agreeCount(int catId,int traitId) {
    int* count=traitCounts.find(countKey(catId,traitId));
    if (count==nullptr) {
        return 0;
    }
    return *count;
}

bool Community::doesAgree(int catId,int traitId,int userId) {
    return agrees.contains(agreeKey(catId,traitId,userId));
}

std::vector<Trait> Community::allTraits() {
    std::vector<Trait> list;
    for (int i=0; i<(int)traitOrder.size(); i++) {
        list.push_back(traits.get(traitOrder[i]));
    }
    return list;
}

std::vector<TraitView> Community::traitsFor(int catId,int userId) {
    std::vector<TraitView> list;
    for (int i=0; i<(int)traitOrder.size(); i++) {
        int traitId=traitOrder[i];
        int count=agreeCount(catId,traitId);
        if (count>0) {
            TraitView v;
            v.trait=traits.get(traitId);
            v.count=count;
            v.mine=doesAgree(catId,traitId,userId);
            list.push_back(v);
        }
    }
    return list;
}

std::vector<Trait> Community::otherTraits(int catId) {
    std::vector<Trait> list;
    for (int i=0; i<(int)traitOrder.size(); i++) {
        if (agreeCount(catId,traitOrder[i])==0) {
            list.push_back(traits.get(traitOrder[i]));
        }
    }
    return list;
}

// like "TRAIT|42|1|7|on". the server adds nothing to it and records it as it is
std::string Community::tapLine(int catId,int traitId,int userId) {
    if (!isTrait(traitId)) {
        throw std::runtime_error("no trait "+std::to_string(traitId));
    }
    std::string onOff="on";
    if (doesAgree(catId,traitId,userId)) {
        onOff="off";   // tapping again takes it back
    }
    return "TRAIT|"+std::to_string(catId)+"|"+std::to_string(traitId)+"|"+std::to_string(userId)+"|"+onOff;
}

// this cat's traits with at least 3 agreements, in the order they were defined
std::vector<TraitView> Community::strongTraits(int catId) {
    std::vector<TraitView> strong;
    std::vector<TraitView> all=traitsFor(catId,-1);   // -1 = nobody, we only need the counts here
    for (int i=0; i<(int)all.size(); i++) {
        if (all[i].count>=BADGE_AGREEMENTS) {
            strong.push_back(all[i]);
        }
    }
    return strong;
}

// merge sort is stable, so two traits with the same count stay in the order they were defined
std::vector<TraitView> Community::badges(int catId) {
    std::vector<TraitView> strong=strongTraits(catId);
    mergeSort(strong,moreAgreedFirst);
    std::vector<TraitView> top;
    for (int i=0; i<(int)strong.size()&&i<MAX_BADGES; i++) {
        top.push_back(strong[i]);
    }
    return top;
}

std::vector<int> Community::catsWithTrait(int traitId) {
    std::vector<int> cats;
    LinkedList<int>* list=taggedCats.find(traitId);
    if (list==nullptr) {
        return cats;
    }
    cats=list->toVector();
    mergeSort(cats,smallerCatIdFirst);
    return cats;
}

// like "before: shy 3, friendly 4" and "after:  friendly 4, shy 3"
std::vector<std::string> Community::rankingWorkings(int catId) {
    std::vector<TraitView> before=strongTraits(catId);
    std::vector<TraitView> after=before;
    mergeSort(after,moreAgreedFirst);
    std::string beforeLine="";
    std::string afterLine="";
    for (int i=0; i<(int)before.size(); i++) {
        if (i>0) {
            beforeLine=beforeLine+", ";
            afterLine=afterLine+", ";
        }
        beforeLine=beforeLine+before[i].trait.label+" "+std::to_string(before[i].count);
        afterLine=afterLine+after[i].trait.label+" "+std::to_string(after[i].count);
    }
    if (before.empty()) {
        beforeLine="(none)";
        afterLine="(none)";
    }
    std::vector<std::string> lines;
    lines.push_back("badges: merge sort over the "+std::to_string(before.size())+" trait(s) with 3+ agreements, most first, keep the top 3");
    lines.push_back("  before: "+beforeLine);
    lines.push_back("  after:  "+afterLine);
    return lines;
}

std::string Community::pickerWorkings(int traitId) {
    int count=(int)catsWithTrait(traitId).size();
    return "hash map: trait "+std::to_string(traitId)+" -> "+std::to_string(count)+" cat id(s), O(1) average, then merge sorted by id";
}
