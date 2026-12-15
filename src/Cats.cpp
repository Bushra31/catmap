#include "Cats.h"

// a line with the wrong number of fields gets refused before anything changes
void Cats::need(std::vector<std::string> f,int count) {
    if ((int)f.size()!=count) {
        throw std::runtime_error(f[0]+" needs "+std::to_string(count-1)+" fields");
    }
}

// so "Biscuit" and "biscuit" sort together
std::string Cats::lowerCase(std::string s) {
    for (int i=0; i<(int)s.size(); i++) {
        if (s[i]>='A'&&s[i]<='Z') {
            s[i]=s[i]-'A'+'a';
        }
    }
    return s;
}

// like find, but a cat that isn't there is an error
Cat* Cats::mustFind(int catId) {
    Cat* cat=cats.find(catId);
    if (cat==nullptr) {
        throw std::runtime_error("no cat "+std::to_string(catId));
    }
    return cat;
}

// newest first. lines come in the order things happened, so a new entry nearly always
// goes right at the start (O(1)). one with an older time gets walked back to where it belongs
void Cats::addToTimeline(Cat* cat,std::string kind,int zoneId,int userId,long long time) {
    TimelineEntry e;
    e.kind=kind;
    e.zoneId=zoneId;
    e.userId=userId;
    e.time=time;
    int pos=0;
    while (pos<cat->timeline.size()&&cat->timeline.get(pos).time>time) {
        pos++;
    }
    cat->timeline.insertAtPos(pos,e);
}

// takes the cat off its old place's list and puts it at the front of the new place's list
void Cats::moveToZone(Cat* cat,int newZone) {
    if (cat->zoneId==newZone) {
        return;   // seen again in the same place, nothing moves
    }
    if (cat->zoneId!=-1) {
        LinkedList<int>* oldList=byZone.find(cat->zoneId);
        if (oldList!=nullptr) {
            oldList->remove(cat->id);
        }
    }
    LinkedList<int>* newList=byZone.find(newZone);
    if (newList==nullptr) {
        byZone.put(newZone,LinkedList<int>());   // first cat ever seen at this place
        newList=byZone.find(newZone);
    }
    newList->insertStart(cat->id);
    cat->zoneId=newZone;
}

// every check comes before any change. the feeding module sees these same lines after us,
// so a line we half applied and then refused would leave the two modules disagreeing
bool Cats::apply(std::vector<std::string> f) {
    std::string type=f[0];

    if (type=="CAT") {
        need(f,7);
        int id=std::stoi(f[1]);
        int zoneId=std::stoi(f[2]);
        std::string name=f[3];
        int userId=std::stoi(f[5]);
        long long time=std::stoll(f[6]);
        if (id<=0||id>1000000) {
            throw std::runtime_error("bad cat id "+f[1]);
        }
        if (cats.contains(id)) {
            throw std::runtime_error("cat id already used: "+f[1]);
        }
        if (zoneId<0) {
            throw std::runtime_error("bad place id "+f[2]);
        }
        if (name=="") {
            throw std::runtime_error("a cat needs a name");
        }
        Cat cat;
        cat.id=id;
        cat.name=name;
        cat.photo=f[4];
        cat.addedBy=userId;
        cat.addedAt=time;
        cat.lastSeen=time;
        cats.put(id,cat);
        Cat* saved=cats.find(id);   // the map keeps its own copy, so change that one
        addToTimeline(saved,"registered",zoneId,userId,time);
        moveToZone(saved,zoneId);
        byName.insert(lowerCase(name),id);
        if (id>biggestId) {
            biggestId=id;
        }
        return true;
    }

    if (type=="SIGHT") {
        need(f,5);
        int catId=std::stoi(f[1]);
        int zoneId=std::stoi(f[2]);
        int userId=std::stoi(f[3]);
        long long time=std::stoll(f[4]);
        if (zoneId<0) {
            throw std::runtime_error("bad place id "+f[2]);
        }
        Cat* cat=mustFind(catId);
        addToTimeline(cat,"seen",zoneId,userId,time);
        cat->sightings++;
        if (time>=cat->lastSeen) {   // an older sighting goes on the timeline but doesn't move the cat
            cat->lastSeen=time;
            moveToZone(cat,zoneId);
        }
        return true;
    }

    if (type=="FEED") {
        // the feeding module checks these the same way, so a line we refuse it would refuse too
        need(f,4);
        int catId=std::stoi(f[1]);
        int userId=std::stoi(f[2]);
        long long time=std::stoll(f[3]);
        if (userId<0) {
            throw std::runtime_error("bad user id "+f[2]);
        }
        Cat* cat=cats.find(catId);
        if (cat==nullptr) {
            return false;   // not a registered cat, so it has no page to go on
        }
        addToTimeline(cat,"fed",-1,userId,time);
        return true;
    }

    if (type=="REMOVE"||type=="RESTORE") {
        if (f.size()<2||f[1]!="cat") {
            return false;   // a feeding photo, the feeding module handles those
        }
        need(f,5);
        Cat* cat=mustFind(std::stoi(f[2]));
        if (type=="REMOVE") {
            cat->photoRemoved=true;
        }
        else {
            cat->photoRemoved=false;
        }
        return true;
    }

    return false;   // not one of ours
}

Cat* Cats::find(int catId) {
    return cats.find(catId);
}

bool Cats::exists(int catId) {
    return cats.contains(catId);
}

int Cats::count() {
    return cats.size();
}

std::string Cats::shownPhoto(int catId) {
    Cat* cat=cats.find(catId);
    if (cat==nullptr||cat->photoRemoved) {
        return "";
    }
    return cat->photo;
}

// ids only ever go up, so a new cat never gets an old cat's id
int Cats::nextCatId() {
    return biggestId+1;
}

std::vector<int> Cats::catsAt(int zoneId) {
    LinkedList<int>* list=byZone.find(zoneId);
    if (list==nullptr) {
        std::vector<int> none;
        return none;
    }
    return list->toVector();
}

// the BST's in-order walk, O(n)
std::vector<int> Cats::catsAZ() {
    return byName.inOrderValues();
}

std::vector<std::string> Cats::namesAZ() {
    return byName.inOrderKeys();
}

// equal names go right in the BST, so they're all down one path. O(h)
std::vector<int> Cats::withName(std::string name) {
    return byName.findAll(lowerCase(name));
}

std::vector<TimelineEntry> Cats::timeline(int catId,int max) {
    std::vector<TimelineEntry> newest;
    Cat* cat=cats.find(catId);
    if (cat==nullptr) {
        return newest;
    }
    std::vector<TimelineEntry> all=cat->timeline.toVector();
    for (int i=0; i<(int)all.size()&&i<max; i++) {
        newest.push_back(all[i]);
    }
    return newest;
}

// takes the spaces off both ends, so " Biscuit " and "Biscuit" are the same name
std::string Cats::cleanName(std::string typed) {
    int start=0;
    int end=(int)typed.size()-1;
    while (start<=end&&typed[start]==' ') {
        start++;
    }
    while (end>=start&&typed[end]==' ') {
        end--;
    }
    if (start>end) {
        return "";   // it was all spaces
    }
    return typed.substr(start,end-start+1);
}

// 1 to 20 characters: letters, numbers, spaces, - _ and '.
// that keeps | out of the log and < > out of the pages
bool Cats::isValidName(std::string name) {
    int length=(int)name.size();
    if (length==0||length>MAX_CAT_NAME) {
        return false;
    }
    if (name[0]==' '||name[length-1]==' ') {
        return false;
    }
    for (int i=0; i<length; i++) {
        char c=name[i];
        bool letter=(c>='a'&&c<='z')||(c>='A'&&c<='Z');
        bool digit=(c>='0'&&c<='9');
        bool extra=(c==' '||c=='-'||c=='_'||c=='\'');
        if (!letter&&!digit&&!extra) {
            return false;
        }
    }
    return true;
}
