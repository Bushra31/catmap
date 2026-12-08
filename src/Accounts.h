#pragma once
#include <string>
#include <vector>
#include <stdexcept>
#include "dsa/CampusTree.h"
#include "dsa/ZoneGraph.h"

// the places part of CatMap, read from the seed:
//   CAMPUS|id|name
//   AREA|id|campusId|name
//   ZONE|id|areaId|name
//   PATH|zoneA|zoneB|minutes
// campus, areas and zones share one set of ids, cause they all live in the same tree.
// nicknames and admins get added here later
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
        return false;     // not one of ours
    }

    std::string campusName() const { return tree.name(tree.rootId()); }
    const std::vector<int>& zoneIds() const { return zones; }   // in seed order
    bool isZone(int id) const { return inZones(id); }
    std::string zoneName(int id) const {
        if (!isZone(id)) throw std::runtime_error("no zone with id " + std::to_string(id));
        return tree.name(id);
    }

private:
    std::vector<int> zones;

    bool inZones(int id) const {
        for (int z : zones) if (z == id) return true;
        return false;
    }

    // a line with the wrong number of fields gets refused before anything changes
    static void need(const std::vector<std::string>& f, size_t count) {
        if (f.size() != count)
            throw std::runtime_error(f[0] + " needs " + std::to_string(count - 1) + " fields");
    }
};
