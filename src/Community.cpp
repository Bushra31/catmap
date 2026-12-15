#include "Community.h"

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
            traitCounts.put(countKey(catId,traitId),agreeCount(catId,traitId)+1);
        }
        else {
            if (!agrees.contains(key)) {
                return true;   // nothing to take back
            }
            agrees.remove(key);
            int count=agreeCount(catId,traitId)-1;
            if (count==0) {
                traitCounts.remove(countKey(catId,traitId));   // nobody agrees any more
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
