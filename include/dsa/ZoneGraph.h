#pragma once
#include <vector>
#include <string>
#include <stdexcept>
#include "dsa/MinHeap.h"

// The campus map: zones joined by walking paths, stored as adjacency lists.
// Each zone keeps a linked list of its paths. Every path is stored in both
// directions, because you can walk it either way.
class ZoneGraph {
    struct Edge {
        int to;         // the zone this path leads to
        int minutes;    // walking time
        Edge* next;     // the next path from the same zone
    };
    std::vector<Edge*> adj;      // adj[zone] = first path leaving that zone
    std::vector<bool> isZone;    // isZone[id] = true if that id is a zone
    int zoneCount = 0;

    void check(int id) const {
        if (id < 0 || id >= (int)isZone.size() || !isZone[id])
            throw std::runtime_error("no zone with id " + std::to_string(id));
    }

public:
    static constexpr long long UNREACHABLE = -1;

    ZoneGraph() = default;
    ZoneGraph(const ZoneGraph&) = delete;
    ZoneGraph& operator=(const ZoneGraph&) = delete;

    ~ZoneGraph() {
        for (Edge* e : adj) {
            while (e != nullptr) {
                Edge* next = e->next;
                delete e;
                e = next;
            }
        }
    }

    void addZone(int id) {
        if (id < 0) throw std::runtime_error("zone ids must be 0 or more");
        if (id >= (int)isZone.size()) {
            isZone.resize(id + 1, false);
            adj.resize(id + 1, nullptr);
        }
        if (isZone[id]) throw std::runtime_error("zone already added: " + std::to_string(id));
        isZone[id] = true;
        zoneCount++;
    }

    // A two-way path between zones a and b that takes `minutes` to walk.
    void addPath(int a, int b, int minutes) {
        check(a);
        check(b);
        if (a == b) throw std::runtime_error("a path must join two different zones");
        if (minutes <= 0) throw std::runtime_error("walking minutes must be positive");
        adj[a] = new Edge{ b, minutes, adj[a] };
        adj[b] = new Edge{ a, minutes, adj[b] };
    }

    // Dijkstra's algorithm: the shortest walking time from `start` to every zone.
    // Returns an array indexed by zone id, with UNREACHABLE where there is no route.
    std::vector<long long> dijkstra(int start) const {
        check(start);
        std::vector<long long> dist(isZone.size(), UNREACHABLE);
        std::vector<bool> done(isZone.size(), false);
        MinHeap<int> heap;
        dist[start] = 0;
        heap.push(start, 0);
        while (!heap.empty()) {
            long long d = heap.peekKey();
            int zone = heap.pop();
            if (done[zone]) continue;          // an older, longer entry: skip it
            done[zone] = true;
            for (Edge* e = adj[zone]; e != nullptr; e = e->next) {
                long long candidate = d + e->minutes;
                if (dist[e->to] == UNREACHABLE || candidate < dist[e->to]) {
                    dist[e->to] = candidate;
                    heap.push(e->to, candidate);
                }
            }
        }
        return dist;
    }

    // Breadth-first search: can every zone be reached from every other zone?
    bool allReachable() const {
        if (zoneCount == 0) return true;
        int start = 0;
        while (!isZone[start]) start++;
        std::vector<bool> seen(isZone.size(), false);
        std::vector<int> queue;    // an array used as a queue: read from `front`
        size_t front = 0;
        queue.push_back(start);
        seen[start] = true;
        int reached = 0;
        while (front < queue.size()) {
            int zone = queue[front++];
            reached++;
            for (Edge* e = adj[zone]; e != nullptr; e = e->next) {
                if (!seen[e->to]) {
                    seen[e->to] = true;
                    queue.push_back(e->to);
                }
            }
        }
        return reached == zoneCount;
    }

    int size() const { return zoneCount; }
};