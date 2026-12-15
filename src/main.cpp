#include "httplib.h"
#include "inja.hpp"
#include "nlohmann/json.hpp"
#include "Store.h"
#include "dsa/Sorting.h"
#include "dsa/Search.h"
#include <ctime>
#include <fstream>
#include <iostream>
#include <mutex>
#include <sstream>
#include <string>

using json=nlohmann::json;

const int NEAREST_SHOWN=5;     // the nearest cats card shows this many
const int HUNGRY_SHOWN=3;      // and the hungriest card this many
const int HERE_SECONDS=3600;   // "you're at" is forgotten after an hour, cause people move around
const int TIMELINE_SHOWN=20;   // a cat's page shows this many things that happened to it
const int MAX_PHOTO_BYTES=10*1024*1024;    // photos up to 10 MB, a phone camera's are 2 to 8
const int MAX_UPLOAD_BYTES=12*1024*1024;   // a whole form with its photo. bigger gets refused straight away

// all of CatMap's data, built from the event log when the server starts
Store store;

// the server answers several phones at the same time, each on its own thread.
// every page that reads or changes the data locks this first, so only one at a time touches it
std::mutex dataLock;

// ---------- little helpers ----------

// the whole file as a string, or "" if it isn't there
std::string readFile(std::string path) {
    std::ifstream in(path,std::ios::binary);
    if (!in) {
        return "";
    }
    std::stringstream text;
    text<<in.rdbuf();
    return text.str();
}

// seconds since 1970, the way every time in the log is written
long long now() {
    return (long long)time(nullptr);
}

// a number from a form or an address, or -1 if it isn't one. only digits, and not so many
// that it won't fit in an int, so "12abc" or "99999999999" can't crash a page
int toNumber(std::string text) {
    if (text==""||text.size()>9) {
        return -1;
    }
    int number=0;
    for (int i=0; i<(int)text.size(); i++) {
        if (text[i]<'0'||text[i]>'9') {
            return -1;
        }
        number=number*10+(text[i]-'0');
    }
    return number;
}

bool endsWith(std::string text,std::string end) {
    if (end.size()>text.size()) {
        return false;
    }
    return text.substr(text.size()-end.size())==end;
}

// "just now", "5 minutes ago", "1 hour ago", "3 days ago". 0 means it never happened
std::string agoText(long long then,long long t) {
    if (then==0) {
        return "never";
    }
    long long seconds=t-then;
    if (seconds<60) {
        return "just now";
    }
    long long minutes=seconds/60;
    if (minutes==1) {
        return "1 minute ago";
    }
    if (minutes<60) {
        return std::to_string(minutes)+" minutes ago";
    }
    long long hours=minutes/60;
    if (hours==1) {
        return "1 hour ago";
    }
    if (hours<24) {
        return std::to_string(hours)+" hours ago";
    }
    long long days=hours/24;
    if (days==1) {
        return "1 day ago";
    }
    return std::to_string(days)+" days ago";
}

// a percentage with 2 decimals, so the page gets 31.92 and not 31.916666666666668
double tidy(double x) {
    return (double)(long long)(x*100+0.5)/100;
}

// one cookie's value, like "abc123" out of "workings=on; catmap=abc123". "" if it's not there
std::string cookieValue(const httplib::Request& req,std::string name) {
    std::string all="; "+req.get_header_value("Cookie");
    std::string lookFor="; "+name+"=";
    size_t at=all.find(lookFor);
    if (at==std::string::npos) {
        return "";
    }
    size_t start=at+lookFor.size();
    size_t end=all.find(';',start);
    if (end==std::string::npos) {
        return all.substr(start);            // it was the last cookie
    }
    return all.substr(start,end-start);
}

// the under the hood panel stays hidden unless this browser went to /workings
bool workingsOn(const httplib::Request& req) {
    return cookieValue(req,"workings")=="on";
}

// who's asking, from the catmap cookie. nullptr if they haven't picked a nickname yet.
// don't keep the pointer after recording a new USER line, the list it points into can move
User* currentUser(const httplib::Request& req) {
    return store.accounts.userByToken(cookieValue(req,"catmap"));
}

// true when the request comes from the laptop CatMap runs on, not from a phone
bool fromThisLaptop(const httplib::Request& req) {
    std::string address=req.remote_addr;
    return address=="127.0.0.1"||address=="::1"||address=="::ffff:127.0.0.1";
}

// the place this browser said it's at in the last hour (the here cookie), or -1
int hereFromCookie(const httplib::Request& req) {
    int zoneId=toNumber(cookieValue(req,"here"));
    if (!store.accounts.isZone(zoneId)) {
        return -1;
    }
    return zoneId;
}

// the "here" cookie for a place, so the map remembers where someone is for an hour
std::string hereCookie(int zoneId) {
    return "here="+std::to_string(zoneId)+"; Path=/; Max-Age="+std::to_string(HERE_SECONDS)+"; SameSite=Lax";
}

// a place's name, or "somewhere" if the id isn't a place any more
std::string placeName(int zoneId) {
    if (!store.accounts.isZone(zoneId)) {
        return "somewhere";
    }
    return store.accounts.zoneName(zoneId);
}

// {id, name} for a place, the way the screens want it
json placeJson(int zoneId) {
    json place;
    place["id"]=zoneId;
    place["name"]=placeName(zoneId);
    return place;
}

// the address a photo in data/photos is opened at, or "" for no photo
std::string photoUrl(std::string file) {
    if (file=="") {
        return "";
    }
    return "/photos/"+file;
}

// red is the hungriest, so it wins when a map dot stands for several cats
int hungerRank(std::string hunger) {
    if (hunger=="red") {
        return 3;
    }
    if (hunger=="orange") {
        return 2;
    }
    return 1;
}

// one cat the way every list of cats on the screens shows it (templates/catrow.html)
json catRow(int catId,long long t,std::string walk) {
    Cat* cat=store.cats.find(catId);
    json row;
    row["id"]=catId;
    row["name"]=cat->name;
    row["photo"]=photoUrl(store.cats.shownPhoto(catId));
    row["hunger"]=store.feeding.hunger(catId,t);
    row["lastSeen"]=placeName(cat->zoneId);
    row["lastSeenAt"]=agoText(cat->lastSeen,t);
    row["lastFed"]=agoText(store.feeding.lastFedAt(catId),t);
    row["walk"]=walk;
    return row;
}

// a cat and how many minutes' walk away it is, for sorting the nearest cats
struct NearCat {
    int catId=0;
    long long minutes=0;
};

// the rule for merge sorting the nearest cats. merge sort is stable, so cats at the same place
// stay in the order the place lists them
bool closerFirst(NearCat a,NearCat b) {
    return a.minutes<b.minutes;
}

// the keys every screen gets: user, message and workings
json pageData(User* u) {
    json data;
    data["user"]["loggedIn"]=false;
    data["user"]["nickname"]="";
    if (u!=nullptr) {
        data["user"]["loggedIn"]=true;
        data["user"]["nickname"]=u->nickname;
    }
    data["message"]="";
    data["workings"]=json::array();
    return data;
}

// fills templates/<name>.html with data and sends it.
// it makes a new inja environment every time, cause inja remembers files it already read
// and then changes to layout.html wouldn't show till a restart.
// autoescape turns < > & " ' in every value into &lt; and so on, so nothing anyone types
// (a name, a search) can turn into HTML on someone's page.
// if the template is broken, the page shows inja's error instead of going blank
void render(httplib::Response& res,std::string name,json data) {
    try {
        inja::Environment env("templates/");
        env.set_html_autoescape(true);
        std::string page=env.render_file(name+".html",data);
        res.set_content(page,"text/html; charset=utf-8");
    }
    catch (std::exception& e) {
        res.status=500;
        res.set_content("couldn't show "+name+".html\n\n"+e.what(),"text/plain; charset=utf-8");
    }
}

// the message line for what ?done= in the address says just happened
std::string doneMessage(std::string done) {
    if (done=="fed") {
        return "Feeding logged. Thank you!";
    }
    if (done=="seen") {
        return "Sighting logged. Thanks!";
    }
    if (done=="toomany") {
        return "That's 5 feedings from you in 10 minutes. Try again in a bit.";
    }
    if (done=="added") {
        return "Cat added. Thank you!";
    }
    if (done=="photo") {
        return "Photo added. Thank you!";
    }
    if (done=="badphoto") {
        return "That file isn't a photo CatMap can show. Try a JPG or PNG under 10 MB.";
    }
    if (done=="removed") {
        return "Photo taken down.";
    }
    if (done=="restored") {
        return "Photo put back.";
    }
    if (done=="photoremoved") {
        return "That photo is taken down.";
    }
    if (done=="adminon") {
        return "You're an admin now. Open any cat to take its photos down. Open localhost:8080/admin again to stop.";
    }
    if (done=="adminoff") {
        return "You're not an admin any more.";
    }
    return "";
}

// ---------- the map page ----------

// a dot for every place where cats were last seen: a cat face for one cat, the count for more,
// coloured by the hungriest cat there
json mapPins(long long t) {
    json pins=json::array();
    std::vector<int> zones=store.accounts.zoneIds();
    for (int i=0; i<(int)zones.size(); i++) {
        std::vector<int> catsHere=store.cats.catsAt(zones[i]);
        double x=0;
        double y=0;
        if (catsHere.empty()||!store.campusMap.dotAt(zones[i],x,y)) {
            continue;
        }
        std::string worst="green";
        std::string names="";
        for (int j=0; j<(int)catsHere.size(); j++) {
            std::string hunger=store.feeding.hunger(catsHere[j],t);
            if (hungerRank(hunger)>hungerRank(worst)) {
                worst=hunger;
            }
            if (j>0) {
                names=names+", ";
            }
            names=names+store.cats.find(catsHere[j])->name;
        }
        json pin;
        pin["x"]=tidy(x);
        pin["y"]=tidy(y);
        pin["hunger"]=worst;
        pin["count"]=(int)catsHere.size();
        pin["title"]=names;
        if (catsHere.size()==1) {
            pin["href"]="/cat/"+std::to_string(catsHere[0]);
        }
        else {
            pin["href"]="/?here="+std::to_string(zones[i]);   // picking the place lists them all
        }
        pins.push_back(pin);
    }
    return pins;
}

// the tap areas, one per place, in % of the map
json mapZones() {
    json list=json::array();
    std::vector<int> zones=store.accounts.zoneIds();
    for (int i=0; i<(int)zones.size(); i++) {
        TapArea a;
        if (!store.campusMap.tapArea(zones[i],a)) {
            continue;
        }
        json z;
        z["id"]=zones[i];
        z["name"]=placeName(zones[i]);
        z["x"]=tidy(a.x);
        z["y"]=tidy(a.y);
        z["w"]=tidy(a.w);
        z["h"]=tidy(a.h);
        z["angle"]=a.angle;
        list.push_back(z);
    }
    return list;
}

// every cat, nearest first: dijkstra gives the walking minutes from here to every place,
// then the cats at each place get those minutes and merge sort puts them in order.
// (the list isn't called near: windows.h turns the words near and far into nothing, left over
// from old 16-bit windows, so a variable called near breaks the build on windows only)
json nearestCats(int here,long long t) {
    std::vector<long long> minutes=store.accounts.map.dijkstra(here);
    std::vector<NearCat> nearby;
    std::vector<int> zones=store.accounts.zoneIds();
    for (int i=0; i<(int)zones.size(); i++) {
        if (zones[i]>=(int)minutes.size()||minutes[zones[i]]==UNREACHABLE) {
            continue;
        }
        std::vector<int> catsHere=store.cats.catsAt(zones[i]);
        for (int j=0; j<(int)catsHere.size(); j++) {
            NearCat n;
            n.catId=catsHere[j];
            n.minutes=minutes[zones[i]];
            nearby.push_back(n);
        }
    }
    mergeSort(nearby,closerFirst);
    json list=json::array();
    for (int i=0; i<(int)nearby.size()&&i<NEAREST_SHOWN; i++) {
        std::string walk="right here";
        if (nearby[i].minutes>0) {
            walk=std::to_string(nearby[i].minutes)+" min walk";
        }
        list.push_back(catRow(nearby[i].catId,t,walk));
    }
    return list;
}

// the activity feed's last 10 things, in words
json recentLines(long long t) {
    json list=json::array();
    std::vector<FeedEvent> events=store.feeding.recent();
    for (int i=0; i<(int)events.size(); i++) {
        Cat* cat=store.cats.find(events[i].catId);
        if (cat==nullptr) {
            continue;
        }
        std::string text=cat->name+" was fed";
        if (events[i].kind=="registered") {
            text=cat->name+" at "+placeName(events[i].zoneId)+" was added";
        }
        else if (events[i].kind=="seen") {
            text=cat->name+" was seen at "+placeName(events[i].zoneId);
        }
        json line;
        line["text"]=text;
        line["when"]=agoText(events[i].time,t);
        list.push_back(line);
    }
    return list;
}

// the main screen. ?here=<place> says where you are (?here=clear forgets it),
// ?q=<name> searches for a cat, ?trait=<id> lists the cats people tagged with a trait
void mapPage(const httplib::Request& req,httplib::Response& res) {
    std::lock_guard<std::mutex> hold(dataLock);
    User* u=currentUser(req);
    if (u==nullptr) {
        res.set_redirect("/hello");
        return;
    }
    long long t=now();
    json data=pageData(u);
    data["message"]=doneMessage(req.get_param_value("done"));

    // where they are: a place they just tapped, or the one from the here cookie
    int here=-1;
    std::string hereParam=req.get_param_value("here");
    if (hereParam=="clear") {
        res.set_header("Set-Cookie","here=; Path=/; Max-Age=0");
    }
    else if (store.accounts.isZone(toNumber(hereParam))) {
        here=toNumber(hereParam);
        res.set_header("Set-Cookie",hereCookie(here));
    }
    else {
        here=hereFromCookie(req);
    }

    // the under the hood panel: what each data structure did for this page
    std::vector<std::string> lines;

    data["zones"]=mapZones();
    data["pins"]=mapPins(t);
    lines.push_back("Dots: "+std::to_string(data["pins"].size())+" place(s) with cats. Each place's cats come from a hash map");
    lines.push_back("  (place id -> linked list of cat ids), so a place's list is found in O(1) on average.");
    data["here"]=nullptr;
    data["nearest"]=json::array();
    if (here!=-1) {
        data["here"]=placeJson(here);
        data["nearest"]=nearestCats(here,t);
        lines.push_back("");
        lines.push_back("Nearest cats: Dijkstra from "+placeName(here)+" over "+std::to_string(store.accounts.map.size())+" places. A min-heap always");
        lines.push_back("  hands back the closest place not finished yet. Then merge sort puts the cats in walking order.");
    }

    // the name search: binary search over the names A to Z, then "did you mean" if nothing starts with it
    std::string typed=req.get_param_value("q");
    data["nameQuery"]="";
    data["nameResults"]=json::array();
    data["didYouMean"]=nullptr;
    if (cleanQuery(typed)!="") {
        std::vector<std::string> names=store.cats.namesAZ();
        std::vector<int> ids=store.cats.catsAZ();
        NameSearch found=searchNames(names,ids,typed);
        data["nameQuery"]=cleanQuery(typed);
        std::string looked="";
        for (int i=0; i<(int)found.steps.size(); i++) {
            if (i>0) {
                looked=looked+" -> ";
            }
            looked=looked+found.steps[i];
        }
        lines.push_back("");
        lines.push_back("Name search \""+cleanQuery(typed)+"\": an in-order walk of the BST (with our own stack, no recursion)");
        lines.push_back("  gave "+std::to_string(names.size())+" names A to Z. Binary search looked at: "+looked);
        lines.push_back("  ("+std::to_string(found.steps.size())+" comparison(s)). "+std::to_string(found.catIds.size())+" name(s) start with it.");
        if (found.catIds.empty()) {
            if (found.didYouMean!="") {
                lines.push_back("  Nothing did, so edit distance (recursion with a memo) checked every name: \""+found.didYouMean+"\" is within 2 edits.");
            }
            else {
                lines.push_back("  Nothing did, and edit distance found no name within 2 edits.");
            }
        }
        for (int i=0; i<(int)found.catIds.size(); i++) {
            data["nameResults"].push_back(catRow(found.catIds[i],t,""));
        }
        if (found.didYouMean!="") {
            std::vector<int> sameName=store.cats.withName(found.didYouMean);
            data["didYouMean"]=store.cats.find(sameName[0])->name;   // the name the way it was typed in
        }
    }

    // browse by trait
    int picked=toNumber(req.get_param_value("trait"));
    data["traits"]=json::array();
    data["pickedTrait"]=nullptr;
    data["traitResults"]=json::array();
    std::vector<Trait> traits=store.community.allTraits();
    for (int i=0; i<(int)traits.size(); i++) {
        json chip;
        chip["id"]=traits[i].id;
        chip["label"]=traits[i].label;
        chip["on"]=(traits[i].id==picked);
        data["traits"].push_back(chip);
        if (traits[i].id==picked) {
            data["pickedTrait"]["id"]=traits[i].id;
            data["pickedTrait"]["label"]=traits[i].label;
            data["pickedTrait"]["tip"]=traits[i].careTip;
        }
    }
    if (store.community.isTrait(picked)) {
        lines.push_back("");
        lines.push_back("Browse by trait: "+store.community.pickerWorkings(picked));
        std::vector<int> tagged=store.community.catsWithTrait(picked);
        for (int i=0; i<(int)tagged.size(); i++) {
            if (store.cats.exists(tagged[i])) {
                data["traitResults"].push_back(catRow(tagged[i],t,""));
            }
        }
    }

    // the hungriest few, from the min-heap in the feeding module
    std::vector<std::string> steps;
    std::vector<int> hungry=store.feeding.hungriest(store.cats.catsAZ(),HUNGRY_SHOWN,steps);
    data["hungry"]=json::array();
    for (int i=0; i<(int)hungry.size(); i++) {
        data["hungry"].push_back(catRow(hungry[i],t,""));
    }

    lines.push_back("");
    for (int i=0; i<(int)steps.size(); i++) {
        lines.push_back("Hungriest: "+steps[i]);
    }

    data["recent"]=recentLines(t);
    lines.push_back("");
    lines.push_back("Just happened: a circular queue holds the last "+std::to_string(FEED_LENGTH)+" things. "+std::to_string(data["recent"].size())+" slot(s) used,");
    lines.push_back("  and once it's full, each new thing pushes the oldest one out.");
    if (workingsOn(req)) {
        data["workings"]=lines;
    }
    render(res,"map",data);
}

// ---------- the cat page ----------

// the cat id from an address like /cat/42/fed, or -1 if there's no such cat
int catFromAddress(const httplib::Request& req) {
    int catId=toNumber(req.matches[1]);
    if (!store.cats.exists(catId)) {
        return -1;
    }
    return catId;
}

void noSuchCat(httplib::Response& res) {
    res.status=404;
    res.set_content("There's no cat with that number. <a href=\"/\">Back to the map</a>","text/html; charset=utf-8");
}

// what happened to this cat, newest first. the cat module's timeline (registered, seen, fed) and the
// feeding module's photos of it eating are each newest first already, so they get merged the way
// merge sort merges two sorted halves: keep taking whichever of the two is newer
json catTimeline(int catId,long long t) {
    std::vector<TimelineEntry> events=store.cats.timeline(catId,TIMELINE_SHOWN);
    std::vector<FeedPhoto> all=store.feeding.photosFor(catId);
    std::vector<FeedPhoto> photos;
    for (int k=0; k<(int)all.size(); k++) {
        if (!all[k].removed) {
            photos.push_back(all[k]);   // photos an admin took down don't show
        }
    }
    json list=json::array();
    int i=0;   // next event
    int j=0;   // next photo
    while ((i<(int)events.size()||j<(int)photos.size())&&(int)list.size()<TIMELINE_SHOWN) {
        bool takePhoto=false;
        if (i>=(int)events.size()) {
            takePhoto=true;
        }
        else if (j<(int)photos.size()&&photos[j].time>=events[i].time) {
            takePhoto=true;   // on a tie the photo wins, cause it's always added after the feeding
        }
        json line;
        if (takePhoto) {
            line["text"]="Photo of it eating";
            line["when"]=agoText(photos[j].time,t);
            line["photo"]=photoUrl(photos[j].file);
            line["photoId"]=photos[j].id;
            j++;
        }
        else {
            std::string text="Fed";
            if (events[i].kind=="registered") {
                text="Registered at "+placeName(events[i].zoneId);
            }
            else if (events[i].kind=="seen") {
                text="Seen at "+placeName(events[i].zoneId);
            }
            line["text"]=text;
            line["when"]=agoText(events[i].time,t);
            line["photo"]="";
            line["photoId"]=0;
            i++;
        }
        list.push_back(line);
    }
    return list;
}

// one cat's page. ?done=fed and so on says what just happened
void catPage(const httplib::Request& req,httplib::Response& res) {
    std::lock_guard<std::mutex> hold(dataLock);
    User* u=currentUser(req);
    if (u==nullptr) {
        res.set_redirect("/hello");
        return;
    }
    int catId=catFromAddress(req);
    if (catId==-1) {
        noSuchCat(res);
        return;
    }
    Cat* cat=store.cats.find(catId);
    long long t=now();
    std::string done=req.get_param_value("done");
    json data=pageData(u);
    data["message"]=doneMessage(done);
    data["isAdmin"]=u->admin;
    data["cat"]["id"]=catId;
    data["cat"]["name"]=cat->name;
    data["cat"]["photo"]=photoUrl(store.cats.shownPhoto(catId));
    data["cat"]["photoRemoved"]=cat->photoRemoved;
    data["cat"]["hunger"]=store.feeding.hunger(catId,t);
    data["cat"]["lastSeen"]=placeName(cat->zoneId);
    data["cat"]["lastSeenAt"]=agoText(cat->lastSeen,t);
    data["cat"]["lastFed"]=agoText(store.feeding.lastFedAt(catId),t);

    // "I saw it at <here>" is one tap when the map knows where they are. otherwise they pick a place
    int here=hereFromCookie(req);
    data["here"]=nullptr;
    if (here!=-1) {
        data["here"]=placeJson(here);
    }
    data["zones"]=json::array();
    std::vector<int> zones=store.accounts.zoneIds();
    for (int i=0; i<(int)zones.size(); i++) {
        data["zones"].push_back(placeJson(zones[i]));
    }

    data["badges"]=json::array();
    std::vector<TraitView> badges=store.community.badges(catId);
    for (int i=0; i<(int)badges.size(); i++) {
        json b;
        b["label"]=badges[i].trait.label;
        b["count"]=badges[i].count;
        b["tip"]=badges[i].trait.careTip;
        data["badges"].push_back(b);
    }
    data["traits"]=json::array();
    std::vector<TraitView> traits=store.community.traitsFor(catId,u->id);
    for (int i=0; i<(int)traits.size(); i++) {
        json chip;
        chip["id"]=traits[i].trait.id;
        chip["label"]=traits[i].trait.label;
        chip["count"]=traits[i].count;
        chip["mine"]=traits[i].mine;
        data["traits"].push_back(chip);
    }
    data["otherTraits"]=json::array();
    std::vector<Trait> others=store.community.otherTraits(catId);
    for (int i=0; i<(int)others.size(); i++) {
        json chip;
        chip["id"]=others[i].id;
        chip["label"]=others[i].label;
        data["otherTraits"].push_back(chip);
    }

    if (workingsOn(req)) {
        std::vector<std::string> lines;
        lines.push_back("Cat "+std::to_string(catId)+": found in a hash map by its id, O(1) on average.");
        lines.push_back("");
        std::vector<std::string> ranking=store.community.rankingWorkings(catId);
        for (int i=0; i<(int)ranking.size(); i++) {
            lines.push_back(ranking[i]);
        }
        lines.push_back("");
        lines.push_back("Timeline: the cat's linked list, newest first, merged with its photos of eating");
        lines.push_back("  the way merge sort merges two sorted halves.");
        lines.push_back("Hunger: the last feeding time. Under 3 hours is 3 fish, under 6 is 2, after that 1.");
        data["workings"]=lines;
    }

    data["confirmFeed"]=(done=="askfeed");
    data["askFeedPhoto"]=(done=="fed");   // right after feeding, offer to add a photo of it eating
    data["timeline"]=catTimeline(catId,t);
    render(res,"cat",data);
}

// "I fed it". the 5 feedings in 10 minutes rule comes first, then a 4th feeding today asks
// "feed anyway?", and saying yes posts again with confirm=1. then the FEED line goes in the log
void fedForm(const httplib::Request& req,httplib::Response& res) {
    std::lock_guard<std::mutex> hold(dataLock);
    User* u=currentUser(req);
    if (u==nullptr) {
        res.set_redirect("/hello");
        return;
    }
    int catId=catFromAddress(req);
    if (catId==-1) {
        noSuchCat(res);
        return;
    }
    long long t=now();
    std::string back="/cat/"+std::to_string(catId);
    if (!store.feeding.canFeed(u->id,t)) {
        res.set_redirect(back+"?done=toomany");
        return;
    }
    if (store.feeding.shouldAsk(catId,t)&&req.get_param_value("confirm")!="1") {
        res.set_redirect(back+"?done=askfeed");
        return;
    }
    store.record("FEED|"+std::to_string(catId)+"|"+std::to_string(u->id)+"|"+std::to_string(t));
    res.set_redirect(back+"?done=fed");
}

// "I saw it at <place>". they're at that place now, so the map remembers it too
void seenForm(const httplib::Request& req,httplib::Response& res) {
    std::lock_guard<std::mutex> hold(dataLock);
    User* u=currentUser(req);
    if (u==nullptr) {
        res.set_redirect("/hello");
        return;
    }
    int catId=catFromAddress(req);
    if (catId==-1) {
        noSuchCat(res);
        return;
    }
    std::string back="/cat/"+std::to_string(catId);
    int zoneId=toNumber(req.get_param_value("zone"));
    if (!store.accounts.isZone(zoneId)) {
        res.set_redirect(back);
        return;
    }
    store.record("SIGHT|"+std::to_string(catId)+"|"+std::to_string(zoneId)+"|"+std::to_string(u->id)+"|"+std::to_string(now()));
    res.set_header("Set-Cookie",hereCookie(zoneId));
    res.set_redirect(back+"?done=seen");
}

// tapping a trait: agree, or take it back if they already agreed. the community module
// works out which and gives the TRAIT line to record
void traitForm(const httplib::Request& req,httplib::Response& res) {
    std::lock_guard<std::mutex> hold(dataLock);
    User* u=currentUser(req);
    if (u==nullptr) {
        res.set_redirect("/hello");
        return;
    }
    int catId=catFromAddress(req);
    if (catId==-1) {
        noSuchCat(res);
        return;
    }
    int traitId=toNumber(req.get_param_value("trait"));
    if (store.community.isTrait(traitId)) {
        store.record(store.community.tapLine(catId,traitId,u->id));
    }
    res.set_redirect("/cat/"+std::to_string(catId));
}

// an admin taking a cat's photo down, or putting it back. the file stays in data/photos,
// the pages and /photos just stop showing it
void catPhotoForm(const httplib::Request& req,httplib::Response& res) {
    std::lock_guard<std::mutex> hold(dataLock);
    User* u=currentUser(req);
    if (u==nullptr) {
        res.set_redirect("/hello");
        return;
    }
    int catId=catFromAddress(req);
    if (catId==-1) {
        noSuchCat(res);
        return;
    }
    if (!u->admin) {
        res.status=403;
        res.set_content("Only admins can take photos down.","text/plain; charset=utf-8");
        return;
    }
    std::string back="/cat/"+std::to_string(catId);
    std::string action=req.get_param_value("action");
    std::string rest="|cat|"+std::to_string(catId)+"|"+std::to_string(u->id)+"|"+std::to_string(now());
    if (action=="remove") {
        store.record("REMOVE"+rest);
        res.set_redirect(back+"?done=removed");
    }
    else if (action=="restore") {
        store.record("RESTORE"+rest);
        res.set_redirect(back+"?done=restored");
    }
    else {
        res.set_redirect(back);
    }
}

// an admin taking down a photo of a cat eating
void feedPhotoRemoveForm(const httplib::Request& req,httplib::Response& res) {
    std::lock_guard<std::mutex> hold(dataLock);
    User* u=currentUser(req);
    if (u==nullptr) {
        res.set_redirect("/hello");
        return;
    }
    int catId=catFromAddress(req);
    if (catId==-1) {
        noSuchCat(res);
        return;
    }
    if (!u->admin) {
        res.status=403;
        res.set_content("Only admins can take photos down.","text/plain; charset=utf-8");
        return;
    }
    std::string back="/cat/"+std::to_string(catId);
    int photoId=toNumber(req.get_param_value("photo"));
    FeedPhoto* p=store.feeding.photo(photoId);
    if (p==nullptr||p->catId!=catId||p->removed) {
        res.set_redirect(back);   // not this cat's photo, or it's down already
        return;
    }
    store.record("REMOVE|feedphoto|"+std::to_string(photoId)+"|"+std::to_string(u->id)+"|"+std::to_string(now()));
    res.set_redirect(back+"?done=photoremoved");
}

// ---------- photos ----------

// what kind of photo some uploaded bytes are, from the first few bytes, which every jpg, png, webp
// and gif file starts with. "jpg", "png", "webp", "gif", or "" for anything else, even if the
// file's name ends in .jpg. that way only real photos get saved
std::string photoKind(std::string bytes) {
    if (bytes.size()<12) {
        return "";
    }
    unsigned char b0=(unsigned char)bytes[0];
    unsigned char b1=(unsigned char)bytes[1];
    unsigned char b2=(unsigned char)bytes[2];
    if (b0==0xFF&&b1==0xD8&&b2==0xFF) {
        return "jpg";
    }
    if (b0==0x89&&bytes.substr(1,3)=="PNG") {
        return "png";
    }
    if (bytes.substr(0,4)=="GIF8") {
        return "gif";
    }
    if (bytes.substr(0,4)=="RIFF"&&bytes.substr(8,4)=="WEBP") {
        return "webp";
    }
    return "";
}

// the photo that came with a form, or "" if there wasn't one
std::string uploadedPhoto(const httplib::Request& req) {
    if (!req.form.has_file("photo")) {
        return "";
    }
    return req.form.get_file("photo").content;
}

// the error for an uploaded photo, or "" if it's fine
std::string photoProblem(std::string bytes) {
    if (bytes=="") {
        return "Add a photo of the cat, so people can recognise it";
    }
    if ((int)bytes.size()>MAX_PHOTO_BYTES) {
        return "That photo is too big. Try one under 10 MB";
    }
    if (photoKind(bytes)=="") {
        return "That file isn't a photo CatMap can show. Try a JPG or PNG";
    }
    return "";
}

// saves a photo as data/photos/<file>. false if it couldn't be written
bool savePhoto(std::string file,std::string bytes) {
    std::ofstream out("data/photos/"+file,std::ios::binary);
    if (!out) {
        return false;
    }
    out.write(bytes.data(),(std::streamsize)bytes.size());
    out.close();
    return !out.fail();
}

// a photo of the cat eating, from the "Add a photo of it eating?" bar after feeding
void feedPhotoForm(const httplib::Request& req,httplib::Response& res) {
    std::lock_guard<std::mutex> hold(dataLock);
    User* u=currentUser(req);
    if (u==nullptr) {
        res.set_redirect("/hello");
        return;
    }
    int catId=catFromAddress(req);
    if (catId==-1) {
        noSuchCat(res);
        return;
    }
    std::string back="/cat/"+std::to_string(catId);
    std::string bytes=uploadedPhoto(req);
    if (photoProblem(bytes)!="") {
        res.set_redirect(back+"?done=badphoto");
        return;
    }
    int photoId=store.feeding.nextPhotoId();
    std::string file="fed-"+std::to_string(photoId)+"."+photoKind(bytes);
    if (!savePhoto(file,bytes)) {
        res.set_redirect(back+"?done=badphoto");
        return;
    }
    store.record("FEEDPHOTO|"+std::to_string(photoId)+"|"+std::to_string(catId)+"|"+file+"|"+std::to_string(u->id)+"|"+std::to_string(now()));
    res.set_redirect(back+"?done=photo");
}

// ---------- adding a cat ----------

// what the add-a-cat screen shows. zoneId -1 = they haven't picked where they are yet
json registerData(User* u,int zoneId,long long t,std::string error) {
    json data=pageData(u);
    data["zones"]=json::array();
    std::vector<int> zones=store.accounts.zoneIds();
    for (int i=0; i<(int)zones.size(); i++) {
        data["zones"].push_back(placeJson(zones[i]));
    }
    data["chosenZone"]=nullptr;
    data["candidates"]=json::array();
    if (store.accounts.isZone(zoneId)) {
        data["chosenZone"]=placeJson(zoneId);
        // the cats already seen here, in case it's one of them. a hash map lookup and a linked list
        std::vector<int> catsHere=store.cats.catsAt(zoneId);
        for (int i=0; i<(int)catsHere.size(); i++) {
            data["candidates"].push_back(catRow(catsHere[i],t,""));
        }
    }
    data["traits"]=json::array();
    std::vector<Trait> traits=store.community.allTraits();
    for (int i=0; i<(int)traits.size(); i++) {
        json chip;
        chip["id"]=traits[i].id;
        chip["label"]=traits[i].label;
        data["traits"].push_back(chip);
    }
    data["error"]=error;
    return data;
}

// /register asks where they are. /register?zone=<place> shows the cats there and the form
void registerPage(const httplib::Request& req,httplib::Response& res) {
    std::lock_guard<std::mutex> hold(dataLock);
    User* u=currentUser(req);
    if (u==nullptr) {
        res.set_redirect("/hello");
        return;
    }
    int zoneId=toNumber(req.get_param_value("zone"));
    json data=registerData(u,zoneId,now(),"");
    if (workingsOn(req)&&store.accounts.isZone(zoneId)) {
        std::vector<std::string> lines;
        lines.push_back("Cats already at "+placeName(zoneId)+": a hash map from place id to a linked list of cat ids,");
        lines.push_back("  "+std::to_string(data["candidates"].size())+" cat(s) here, found in O(1) on average.");
        lines.push_back("A new name is checked with isValidName() before it goes in the log,");
        lines.push_back("  so | < > can't get into events.log or onto a page.");
        data["workings"]=lines;
    }
    render(res,"register",data);
}

// adding a cat: check everything first, save the photo as data/photos/cat-<id>.jpg (or .png and so on),
// then a CAT line, and a TRAIT line for each trait they ticked
void registerForm(const httplib::Request& req,httplib::Response& res) {
    std::lock_guard<std::mutex> hold(dataLock);
    User* u=currentUser(req);
    if (u==nullptr) {
        res.set_redirect("/hello");
        return;
    }
    long long t=now();
    int zoneId=toNumber(req.form.get_field("zone"));
    if (!store.accounts.isZone(zoneId)) {
        res.set_redirect("/register");
        return;
    }
    std::string name=store.cats.cleanName(req.form.get_field("name"));
    std::string bytes=uploadedPhoto(req);
    std::string error="";
    if (!store.cats.isValidName(name)) {
        error="Pick a name of 1 to 20 letters, numbers or spaces";
    }
    else {
        error=photoProblem(bytes);
    }
    int catId=store.cats.nextCatId();
    std::string file="cat-"+std::to_string(catId)+"."+photoKind(bytes);
    if (error==""&&!savePhoto(file,bytes)) {
        error="Couldn't save the photo. Try again";
    }
    if (error!="") {
        render(res,"register",registerData(u,zoneId,t,error));
        return;
    }
    store.record("CAT|"+std::to_string(catId)+"|"+std::to_string(zoneId)+"|"+name+"|"+file+"|"+std::to_string(u->id)+"|"+std::to_string(t));
    std::vector<std::string> ticked=req.form.get_fields("trait");
    for (int i=0; i<(int)ticked.size(); i++) {
        int traitId=toNumber(ticked[i]);
        if (store.community.isTrait(traitId)&&!store.community.doesAgree(catId,traitId,u->id)) {
            store.record(store.community.tapLine(catId,traitId,u->id));
        }
    }
    res.set_header("Set-Cookie",hereCookie(zoneId));   // they're there, so the map knows too
    res.set_redirect("/cat/"+std::to_string(catId)+"?done=added");
}

// "image/jpeg" for a .jpg and so on, or "" for anything that isn't a photo
std::string photoType(std::string file) {
    if (endsWith(file,".jpg")) {
        return "image/jpeg";
    }
    if (endsWith(file,".png")) {
        return "image/png";
    }
    if (endsWith(file,".webp")) {
        return "image/webp";
    }
    if (endsWith(file,".gif")) {
        return "image/gif";
    }
    return "";
}

// the number in a photo's file name: photoNumber("cat-12.jpg","cat-") is 12. -1 if it doesn't fit
int photoNumber(std::string file,std::string start) {
    if (file.size()<=start.size()||file.substr(0,start.size())!=start) {
        return -1;
    }
    size_t dot=file.find('.');
    if (dot==std::string::npos) {
        return -1;
    }
    return toNumber(file.substr(start.size(),dot-start.size()));
}

// /photos/cat-12.jpg or /photos/fed-3.jpg, from data/photos. only photos that are still up get sent,
// so a photo an admin took down can't be opened even by someone who saved its address
void photoFile(const httplib::Request& req,httplib::Response& res) {
    std::lock_guard<std::mutex> hold(dataLock);
    std::string file=req.matches[1];
    bool shown=false;
    int catId=photoNumber(file,"cat-");
    if (catId>0&&store.cats.shownPhoto(catId)==file) {
        shown=true;
    }
    int photoId=photoNumber(file,"fed-");
    if (photoId>0) {
        FeedPhoto* p=store.feeding.photo(photoId);
        if (p!=nullptr&&!p->removed&&p->file==file) {
            shown=true;
        }
    }
    std::string bytes="";
    if (shown&&photoType(file)!="") {
        bytes=readFile("data/photos/"+file);
    }
    if (bytes=="") {
        res.status=404;
        res.set_content("no such photo","text/plain; charset=utf-8");
        return;
    }
    res.set_content(bytes,photoType(file));
}

// ---------- signing in ----------

// "what should we call you?"
void helloPage(const httplib::Request& req,httplib::Response& res) {
    std::lock_guard<std::mutex> hold(dataLock);
    if (currentUser(req)!=nullptr) {
        res.set_redirect("/");   // already has a nickname
        return;
    }
    json data=pageData(nullptr);
    data["error"]="";
    render(res,"hello",data);
}

// picking a nickname: check it, write a USER line, and leave a cookie so the browser stays signed in
void helloForm(const httplib::Request& req,httplib::Response& res) {
    std::lock_guard<std::mutex> hold(dataLock);
    if (currentUser(req)!=nullptr) {
        res.set_redirect("/");
        return;
    }
    std::string nickname=store.accounts.cleanNickname(req.get_param_value("nickname"));
    std::string error="";
    if (!store.accounts.isValidNickname(nickname)) {
        error="Pick a nickname of 1 to 20 letters, numbers or spaces";
    }
    else if (store.accounts.nicknameTaken(nickname)) {
        error="Someone's already called that. Try another one";
    }
    if (error!="") {
        json data=pageData(nullptr);
        data["error"]=error;
        render(res,"hello",data);
        return;
    }

    std::string token=store.accounts.newToken();
    int id=store.accounts.nextUserId();
    store.record("USER|"+std::to_string(id)+"|"+nickname+"|"+token+"|"+std::to_string(now()));
    // the cookie lasts a year. HttpOnly = the page's javascript can't read it
    res.set_header("Set-Cookie","catmap="+token+"; Path=/; Max-Age=31536000; HttpOnly; SameSite=Lax");
    res.set_redirect("/");
}

// ---------- the demo laptop's switches ----------

// switches admin on or off for whoever's signed in, but only on the laptop running CatMap.
// phones get told no, so nobody can make themselves an admin from their phone
void adminSwitch(const httplib::Request& req,httplib::Response& res) {
    std::lock_guard<std::mutex> hold(dataLock);
    User* u=currentUser(req);
    if (u==nullptr) {
        res.set_redirect("/hello");
        return;
    }
    if (!fromThisLaptop(req)) {
        res.status=403;
        res.set_content("Admin can only be switched on at the laptop running CatMap. Open localhost:8080/admin there.",
            "text/plain; charset=utf-8");
        return;
    }
    std::string onOff="on";
    if (u->admin) {
        onOff="off";
    }
    store.record("ADMIN|"+std::to_string(u->id)+"|"+onOff+"|"+std::to_string(now()));
    res.set_redirect("/?done=admin"+onOff);   // the map page then says which way it went
}

// a screen filled with its sample data, so screens can be made before the real data exists.
// /preview/map = templates/map.html filled with static/sample/map.json
void previewPage(const httplib::Request& req,httplib::Response& res) {
    std::string name=req.matches[1];
    std::string sample=readFile("static/sample/"+name+".json");
    if (sample=="") {
        res.status=404;
        res.set_content("there's no static/sample/"+name+".json yet","text/plain; charset=utf-8");
        return;
    }
    json data;
    try {
        data=json::parse(sample);
    }
    catch (std::exception& e) {
        res.status=500;
        res.set_content("static/sample/"+name+".json isn't valid JSON\n\n"+e.what(),"text/plain; charset=utf-8");
        return;
    }
    render(res,name,data);
}

// turns the under the hood panel on or off, only for the browser that opened it (the demo laptop)
void workingsSwitch(const httplib::Request& req,httplib::Response& res) {
    std::string cookie="workings=on; Path=/; Max-Age=31536000";
    if (workingsOn(req)) {
        cookie="workings=off; Path=/; Max-Age=31536000";
    }
    res.set_header("Set-Cookie",cookie);
    res.set_redirect("/");
}

// httplib calls this for every error page. only one needs words added: a form bigger than
// MAX_UPLOAD_BYTES is refused before any page sees it, and would otherwise come back blank.
// the request isn't needed, so its name is left out
void errorPage(const httplib::Request&,httplib::Response& res) {
    if (res.status==413) {
        res.set_content("That photo is too big for CatMap. Go back and pick one under 10 MB.","text/plain; charset=utf-8");
    }
}

#ifdef _WIN32
// httplib normally turns on SO_REUSEADDR, and on windows that lets a second program
// take a port that's already in use, so two CatMap windows would both "run".
// setting no options means a second CatMap can't start, and closing and restarting still works
void noSocketOptions(socket_t sock) {
}
#endif

int main() {
    store.start();
    std::cout<<"Replayed "<<store.linesReplayed()<<" events from data/events.log\n";

    httplib::Server server;
    server.set_payload_max_length(MAX_UPLOAD_BYTES);
    server.set_error_handler(errorPage);

    // style.css, map.js, the fonts and the sample files come straight from the static folder
    server.set_mount_point("/static","static");

    server.Get("/",mapPage);
    server.Get("/cat/([0-9]+)",catPage);
    server.Post("/cat/([0-9]+)/fed",fedForm);
    server.Post("/cat/([0-9]+)/seen",seenForm);
    server.Post("/cat/([0-9]+)/trait",traitForm);
    server.Post("/cat/([0-9]+)/photo",catPhotoForm);
    server.Post("/cat/([0-9]+)/feedphoto/remove",feedPhotoRemoveForm);
    server.Post("/cat/([0-9]+)/feedphoto",feedPhotoForm);
    server.Get("/register",registerPage);
    server.Post("/register",registerForm);
    server.Get("/photos/([a-z0-9.-]+)",photoFile);
    server.Get("/hello",helloPage);
    server.Post("/hello",helloForm);
    server.Get("/admin",adminSwitch);
    server.Get("/preview/([a-z]+)",previewPage);
    server.Get("/workings",workingsSwitch);

#ifdef _WIN32
    server.set_socket_options(noSocketOptions);
#endif

    // grab the port first, so a second CatMap window says what's wrong instead of just closing
    if (!server.bind_to_port("0.0.0.0",8080)) {
        std::cout<<"CatMap couldn't start: something else is already using port 8080.\n";
        std::cout<<"Close the other CatMap window and run it again.\n";
        return 1;
    }
    std::cout<<"CatMap is running at http://localhost:8080\n";
    server.listen_after_bind();
    return 0;
}
