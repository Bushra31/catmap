#pragma once
#include <vector>
#include <stdexcept>

// Limits how often one person can do something, e.g. at most 5 feedings in
// 10 minutes. Each person has a queue of the times of their recent actions:
// new times join at the back, and times that fall out of the window leave
// from the front.
class RateLimiter {
    struct TimeNode {
        long long time;
        TimeNode* next;
    };
    struct TimeQueue {             // a linked queue: oldest time at the front
        TimeNode* front = nullptr;
        TimeNode* back = nullptr;
        int count = 0;
    };

    int maxActions;
    long long windowSeconds;
    std::vector<TimeQueue> queues;    // queues[userId]; user ids are small numbers

    static void enqueue(TimeQueue& q, long long time) {
        TimeNode* n = new TimeNode{ time, nullptr };
        if (q.back == nullptr) q.front = n;
        else q.back->next = n;
        q.back = n;
        q.count++;
    }

    static void dequeue(TimeQueue& q) {
        TimeNode* old = q.front;
        q.front = old->next;
        if (q.front == nullptr) q.back = nullptr;
        delete old;
        q.count--;
    }

public:
    RateLimiter(int maxActions, long long windowSeconds)
        : maxActions(maxActions), windowSeconds(windowSeconds) {
        if (maxActions <= 0 || windowSeconds <= 0)
            throw std::runtime_error("limits must be positive");
    }
    RateLimiter(const RateLimiter&) = delete;
    RateLimiter& operator=(const RateLimiter&) = delete;

    ~RateLimiter() {
        for (TimeQueue& q : queues)
            while (q.front != nullptr) dequeue(q);
    }

    // True (and the action is recorded) if this person is under the limit.
    // False (and nothing is recorded) if they've done too many recently.
    bool allow(int userId, long long now) {
        if (!wouldAllow(userId, now)) return false;
        enqueue(queues[userId], now);
        return true;
    }

    // same check as allow() but nothing gets recorded. the server asks this first,
    // and the action only counts once its line is in the log
    bool wouldAllow(int userId, long long now) {
        if (userId < 0) throw std::runtime_error("user ids must be 0 or more");
        if (userId >= (int)queues.size()) queues.resize(userId + 1);
        TimeQueue& q = queues[userId];
        while (q.front != nullptr && q.front->time <= now - windowSeconds)
            dequeue(q);                          // forget actions outside the window
        return q.count < maxActions;
    }
};