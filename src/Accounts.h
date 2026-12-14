#pragma once
#include <string>
#include <vector>
#include <random>
#include <stdexcept>
#include "dsa/CampusTree.h"
#include "dsa/ZoneGraph.h"

// places, from the seed:
//   CAMPUS|id|name
//   AREA|id|campusId|name
//   ZONE|id|areaId|name
//   PATH|zoneA|zoneB|minutes
// the campus, areas and places share one set of ids, cause they all live in the same tree.
//
// people, written by the server as it happens:
//   USER|userId|nickname|token|time   someone picked a nickname. the token sits in their browser's cookie
//   ADMIN|userId|on or off|time       admin switched on or off, only allowed on the laptop running CatMap

struct User {
    int id=0;
    std::string nickname;
    std::string token;       // what the browser's cookie holds, so we know who's who
    long long joinedAt=0;
    bool admin=false;
};

class Accounts {
public:
    CampusTree tree;     // campus -> areas -> places
    ZoneGraph map;       // places joined by walkways

private:
    std::vector<int> zones;      // place ids, in the order the seed lists them
    std::vector<User> users;

    // a line with the wrong number of fields gets refused before anything changes
    void need(std::vector<std::string> f,int count) {
        if ((int)f.size()!=count) {
            throw std::runtime_error(f[0]+" needs "+std::to_string(count-1)+" fields");
        }
    }

    std::string lower(std::string s) {
        for (int i=0; i<(int)s.size(); i++) {
            if (s[i]>='A'&&s[i]<='Z') {
                s[i]=s[i]-'A'+'a';
            }
        }
        return s;
    }

public:
    // reads one log line. true if it was one of ours
    bool apply(std::vector<std::string> f) {
        std::string type=f[0];
        if (type=="CAMPUS") {
            need(f,3);
            tree.add(std::stoi(f[1]),-1,f[2]);
            return true;
        }
        if (type=="AREA") {
            need(f,4);
            tree.add(std::stoi(f[1]),std::stoi(f[2]),f[3]);
            return true;
        }
        if (type=="ZONE") {
            need(f,4);
            int id=std::stoi(f[1]);
            tree.add(id,std::stoi(f[2]),f[3]);
            map.addZone(id);
            zones.push_back(id);
            return true;
        }
        if (type=="PATH") {
            need(f,4);
            map.addPath(std::stoi(f[1]),std::stoi(f[2]),std::stoi(f[3]));
            return true;
        }
        if (type=="USER") {
            need(f,5);
            User u;
            u.id=std::stoi(f[1]);
            u.nickname=f[2];
            u.token=f[3];
            u.joinedAt=std::stoll(f[4]);
            if (user(u.id)!=nullptr) {
                throw std::runtime_error("user id already used: "+f[1]);
            }
            if (!isValidNickname(u.nickname)) {
                throw std::runtime_error("bad nickname: "+f[2]);
            }
            users.push_back(u);
            return true;
        }
        if (type=="ADMIN") {
            need(f,4);
            User* u=user(std::stoi(f[1]));
            if (u==nullptr) {
                throw std::runtime_error("ADMIN for unknown user "+f[1]);
            }
            if (f[2]=="on") {
                u->admin=true;
            }
            else if (f[2]=="off") {
                u->admin=false;
            }
            else {
                throw std::runtime_error("ADMIN needs on or off");
            }
            return true;
        }
        return false;   // not one of ours
    }

    // ----- places -----

    std::string campusName() {
        return tree.name(tree.rootId());
    }

    std::vector<int> zoneIds() {
        return zones;
    }

    bool isZone(int id) {
        for (int i=0; i<(int)zones.size(); i++) {
            if (zones[i]==id) {
                return true;
            }
        }
        return false;
    }

    std::string zoneName(int id) {
        if (!isZone(id)) {
            throw std::runtime_error("no zone with id "+std::to_string(id));
        }
        return tree.name(id);
    }

    // ----- people -----
    // a campus has a few hundred people at most, so a plain list checked from start to end is fine

    // nullptr if there's nobody with that id
    User* user(int id) {
        for (int i=0; i<(int)users.size(); i++) {
            if (users[i].id==id) {
                return &users[i];
            }
        }
        return nullptr;
    }

    // who a browser belongs to, from its cookie. nullptr if nobody
    User* userByToken(std::string token) {
        if (token=="") {
            return nullptr;
        }
        for (int i=0; i<(int)users.size(); i++) {
            if (users[i].token==token) {
                return &users[i];
            }
        }
        return nullptr;
    }

    int nextUserId() {
        int biggest=0;
        for (int i=0; i<(int)users.size(); i++) {
            if (users[i].id>biggest) {
                biggest=users[i].id;
            }
        }
        return biggest+1;
    }

    int userCount() {
        return (int)users.size();
    }

    // nicknames are unique, ignoring caps, so "Ali" and "ali" can't both exist
    bool nicknameTaken(std::string nickname) {
        std::string wanted=lower(nickname);
        for (int i=0; i<(int)users.size(); i++) {
            if (lower(users[i].nickname)==wanted) {
                return true;
            }
        }
        return false;
    }

    // takes the spaces off both ends, so " ali " and "ali" are the same nickname
    std::string cleanNickname(std::string typed) {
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
    bool isValidNickname(std::string name) {
        int length=(int)name.size();
        if (length==0||length>20) {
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

    // 32 random hex characters for the browser's cookie, way too many to guess.
    // random_device asks the computer for real random numbers, not ones from a formula
    std::string newToken() {
        std::random_device rd;
        std::string hex="0123456789abcdef";
        std::string token="";
        for (int i=0; i<32; i++) {
            token=token+hex[rd()%16];
        }
        return token;
    }
};
