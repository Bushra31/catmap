#pragma once
#include <vector>
#include <stdexcept>

// stops one person doing something too often, like more than 5 feedings in 10 minutes.
// every person has a linked queue of the times they did it:
// new times join at the back, and times that are too old leave from the front
class RateLimiter {
private:
    struct TimeNode {
        long long time;
        TimeNode* next;
    };

    // a linked queue, oldest time at the front
    struct TimeQueue {
        TimeNode* front=nullptr;
        TimeNode* back=nullptr;
        int count=0;
    };

    int maxActions;
    long long windowSeconds;
    std::vector<TimeQueue> queues;   // queues[userId], user ids are small numbers

    void enqueue(TimeQueue& q,long long time) {
        TimeNode* newNode=new TimeNode;
        newNode->time=time;
        newNode->next=nullptr;
        if (q.back==nullptr) {
            q.front=newNode;    // the queue was empty
        }
        else {
            q.back->next=newNode;
        }
        q.back=newNode;
        q.count++;
    }

    void dequeue(TimeQueue& q) {
        TimeNode* temp=q.front;
        q.front=q.front->next;
        if (q.front==nullptr) {
            q.back=nullptr;     // that was the last one
        }
        delete temp;
        q.count--;
    }

public:
    // e.g. RateLimiter(5,600) = at most 5 times in any 600 seconds
    RateLimiter(int limit,long long window) {
        if (limit<=0||window<=0) {
            throw std::runtime_error("limits must be positive");
        }
        maxActions=limit;
        windowSeconds=window;
    }

    ~RateLimiter() {
        for (int i=0; i<(int)queues.size(); i++) {
            while (queues[i].front!=nullptr) {
                dequeue(queues[i]);
            }
        }
    }

    // only checks, nothing gets recorded. the server asks this first,
    // and the action only counts once its line is in the log
    bool wouldAllow(int userId,long long now) {
        if (userId<0) {
            throw std::runtime_error("user ids must be 0 or more");
        }
        if (userId>=(int)queues.size()) {
            queues.resize(userId+1);
        }
        TimeQueue& q=queues[userId];
        // forget the times that are outside the window now
        while (q.front!=nullptr&&q.front->time<=now-windowSeconds) {
            dequeue(q);
        }
        return q.count<maxActions;
    }

    // true, and the time gets recorded, if this person is under the limit.
    // false, and nothing is recorded, if they've done it too many times lately
    bool allow(int userId,long long now) {
        if (!wouldAllow(userId,now)) {
            return false;
        }
        enqueue(queues[userId],now);
        return true;
    }
};
