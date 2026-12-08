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
// campus, areas and zones share one set of ids, cause they all live in the same tree.
//
// people, written by the server as they happen:
//   USER|userId|nickname|token|time      someone picked a nickname. the token sits in their browser's cookie
//   ADMIN|userId|on or off|time          admin switched on or off, only possible on the laptop running CatMap

struct User {
    int id = 0;
    std::string nickname;
    std::string token;        // what the browser's cookie holds, so we know who's who
    long long joinedAt = 0;
    bool admin = false;
};

class Accounts {
public:
    CampusTree tree;      // campus -> areas -> zones
    ZoneGraph map;        // zones joined by walking paths

    bool apply(const std::vector<std::string>& f) {
        const std::string& type = f[0];
        if (type == "CAMPUS") {
            need(f, 3);
            tree.add(std::stoi(f[1]), -1, f[2]);
            return true;
        }
        if (type == "AREA") {
            need(f, 4);
            tree.add(std::stoi(f[1]), std::stoi(f[2]), f[3]);
            return true;
        }
        if (type == "ZONE") {
            need(f, 4);
            int id = std::stoi(f[1]);
            tree.add(id, std::stoi(f[2]), f[3]);
            map.addZone(id);
            zones.push_back(id);
            return true;
        }
        if (type == "PATH") {
            need(f, 4);
            map.addPath(std::stoi(f[1]), std::stoi(f[2]), std::stoi(f[3]));
            return true;
        }
        if (type == "USER") {
            need(f, 5);
            User u;
            u.id = std::stoi(f[1]);
            u.nickname = f[2];
            u.token = f[3];
            u.joinedAt = std::stoll(f[4]);
            if (user(u.id) != nullptr) throw std::runtime_error("user id already used: " + f[1]);
            if (!isValidNickname(u.nickname)) throw std::runtime_error("bad nickname: " + f[2]);
            users.push_back(u);
            return true;
        }
        if (type == "ADMIN") {
            need(f, 4);
            User* u = findUser(std::stoi(f[1]));
            if (u == nullptr) throw std::runtime_error("ADMIN for unknown user " + f[1]);
            if (f[2] != "on" && f[2] != "off") throw std::runtime_error("ADMIN needs on or off");
            u->admin = (f[2] == "on");
            return true;
        }
        return false;     // not one of ours
    }

    // ----- places -----
    std::string campusName() const { return tree.name(tree.rootId()); }
    const std::vector<int>& zoneIds() const { return zones; }   // in seed order
    bool isZone(int id) const {
        for (int z : zones) if (z == id) return true;
        return false;
    }
    std::string zoneName(int id) const {
        if (!isZone(id)) throw std::runtime_error("no zone with id " + std::to_string(id));
        return tree.name(id);
    }

    // ----- people -----
    // a campus has a few hundred people at most, so a plain array searched start to end is fine here
    const User* user(int id) const {
        for (const User& u : users) if (u.id == id) return &u;
        return nullptr;
    }
    const User* userByToken(const std::string& token) const {
        if (token.empty()) return nullptr;
        for (const User& u : users) if (u.token == token) return &u;
        return nullptr;
    }
    int nextUserId() const {
        int biggest = 0;
        for (const User& u : users) if (u.id > biggest) biggest = u.id;
        return biggest + 1;
    }
    int userCount() const { return (int)users.size(); }

    // nicknames are unique, ignoring caps, so "Ali" and "ali" can't both exist
    bool nicknameTaken(const std::string& nickname) const {
        std::string wanted = lower(nickname);
        for (const User& u : users) if (lower(u.nickname) == wanted) return true;
        return false;
    }

    // spaces off both ends, so " ali " and "ali" are the same nickname
    static std::string cleanNickname(const std::string& typed) {
        size_t start = typed.find_first_not_of(' ');
        if (start == std::string::npos) return "";
        size_t end = typed.find_last_not_of(' ');
        return typed.substr(start, end - start + 1);
    }

    // 1-20 chars: letters, digits, spaces, - _ and '. keeps | out of the log and < > out of the pages
    static bool isValidNickname(const std::string& name) {
        if (name.empty() || name.size() > 20 || name.front() == ' ' || name.back() == ' ') return false;
        for (char c : name) {
            bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
                      c == ' ' || c == '-' || c == '_' || c == '\'';
            if (!ok) return false;
        }
        return true;
    }

    // 32 random hex characters for the browser's cookie. too many to guess
    static std::string newToken() {
        static std::random_device seed;
        static std::mt19937_64 gen(((unsigned long long)seed() << 32) ^ seed());
        const char* hex = "0123456789abcdef";
        std::string token;
        for (int i = 0; i < 32; i++) token += hex[gen() % 16];
        return token;
    }

private:
    std::vector<int> zones;
    std::vector<User> users;

    User* findUser(int id) {
        for (User& u : users) if (u.id == id) return &u;
        return nullptr;
    }

    static std::string lower(std::string s) {
        for (char& c : s) if (c >= 'A' && c <= 'Z') c = c - 'A' + 'a';
        return s;
    }

    // a line with the wrong number of fields gets refused before anything changes
    static void need(const std::vector<std::string>& f, size_t count) {
        if (f.size() != count)
            throw std::runtime_error(f[0] + " needs " + std::to_string(count - 1) + " fields");
    }
};
