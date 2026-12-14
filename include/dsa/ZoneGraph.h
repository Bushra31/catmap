#pragma once
#include <vector>
#include <string>
#include <stdexcept>
#include "dsa/MinHeap.h"

// what dijkstra gives a place you can't walk to
const long long UNREACHABLE=-1;

// the walkways on campus as a graph: places are the vertices, walkways are the edges.
// it's an adjacency list, so each place has a linked list of the walkways leaving it.
// every walkway gets stored twice (a -> b and b -> a) because you can walk it both ways
class ZoneGraph {
private:
    struct Edge {
        int to;        // the place this walkway goes to
        int minutes;   // how long it takes to walk
        Edge* next;    // the next walkway from the same place
    };

    std::vector<Edge*> adj;      // adj[place] = first walkway leaving that place
    std::vector<bool> isZone;    // isZone[id] = true if that id is a place
    int zoneCount;

    void check(int id) {
        if (id<0||id>=(int)isZone.size()||!isZone[id]) {
            throw std::runtime_error("no zone with id "+std::to_string(id));
        }
    }

    // puts a new edge at the front of a place's list, O(1)
    void addEdge(int from,int to,int minutes) {
        Edge* newEdge=new Edge;
        newEdge->to=to;
        newEdge->minutes=minutes;
        newEdge->next=adj[from];
        adj[from]=newEdge;
    }

public:
    ZoneGraph() {
        zoneCount=0;
    }

    ~ZoneGraph() {
        for (int i=0; i<(int)adj.size(); i++) {
            Edge* temp=adj[i];
            while (temp!=nullptr) {
                Edge* next=temp->next;
                delete temp;
                temp=next;
            }
        }
    }

    void addZone(int id) {
        if (id<0) {
            throw std::runtime_error("zone ids must be 0 or more");
        }
        if (id>=(int)isZone.size()) {
            isZone.resize(id+1,false);
            adj.resize(id+1,nullptr);
        }
        if (isZone[id]) {
            throw std::runtime_error("zone already added: "+std::to_string(id));
        }
        isZone[id]=true;
        zoneCount++;
    }

    // a walkway between places a and b that takes this many minutes
    void addPath(int a,int b,int minutes) {
        check(a);
        check(b);
        if (a==b) {
            throw std::runtime_error("a path must join two different zones");
        }
        if (minutes<=0) {
            throw std::runtime_error("walking minutes must be positive");
        }
        addEdge(a,b,minutes);
        addEdge(b,a,minutes);
    }

    // dijkstra's algorithm: the shortest walking time from start to every place.
    // the answer is an array, answer[place] = minutes, or UNREACHABLE if there's no way there.
    // the min heap always hands back the closest place we haven't finished yet
    std::vector<long long> dijkstra(int start) {
        check(start);
        std::vector<long long> dist(isZone.size(),UNREACHABLE);
        std::vector<bool> done(isZone.size(),false);
        MinHeap<int> heap;
        dist[start]=0;
        heap.push(start,0);

        while (!heap.empty()) {
            long long d=heap.peekKey();
            int zone=heap.pop();
            if (done[zone]) {
                continue;   // an old, longer entry for a place we already finished
            }
            done[zone]=true;

            Edge* e=adj[zone];
            while (e!=nullptr) {
                long long newDist=d+e->minutes;
                if (dist[e->to]==UNREACHABLE||newDist<dist[e->to]) {
                    dist[e->to]=newDist;     // found a quicker way there
                    heap.push(e->to,newDist);
                }
                e=e->next;
            }
        }
        return dist;
    }

    // breadth first search: can you walk from one place to every other place?
    bool allReachable() {
        if (zoneCount==0) {
            return true;
        }
        int start=0;
        while (!isZone[start]) {
            start++;
        }
        std::vector<bool> seen(isZone.size(),false);
        std::vector<int> queue;   // used as a queue: we read from front and add at the back
        int front=0;
        queue.push_back(start);
        seen[start]=true;
        int reached=0;

        while (front<(int)queue.size()) {
            int zone=queue[front];
            front++;
            reached++;
            Edge* e=adj[zone];
            while (e!=nullptr) {
                if (!seen[e->to]) {
                    seen[e->to]=true;
                    queue.push_back(e->to);
                }
                e=e->next;
            }
        }
        return reached==zoneCount;
    }

    int size() {
        return zoneCount;
    }
};
