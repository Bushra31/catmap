#pragma once
#include <vector>
#include <stdexcept>

// a circular queue: a fixed-size array where the front and back go round and round.
// the activity feed keeps the last 10 things that happened in one of these.
// when it's full, a new item pushes the oldest one out, so it never grows past capacity.
//
//   capacity 4, after pushing a b c d e:   [ e | b | c | d ]
//                                            ^back ^front (oldest)
template <typename T>
class CircularQueue {
    T* items;          // the array, made once in the constructor
    int cap;
    int front = 0;     // index of the oldest item
    int count = 0;

public:
    explicit CircularQueue(int capacity) : items(nullptr), cap(capacity) {
        if (capacity <= 0) throw std::runtime_error("capacity must be at least 1");
        items = new T[capacity];
    }
    CircularQueue(const CircularQueue&) = delete;             // copying would share the array,
    CircularQueue& operator=(const CircularQueue&) = delete;  // so it's switched off
    ~CircularQueue() { delete[] items; }

    // adds at the back. if it's full the oldest item drops off the front first. O(1)
    void push(const T& value) {
        if (count == cap) {
            front = (front + 1) % cap;
            count--;
        }
        items[(front + count) % cap] = value;
        count++;
    }

    // takes the oldest item off the front. O(1)
    T pop() {
        if (count == 0) throw std::runtime_error("pop from an empty queue");
        T value = items[front];
        front = (front + 1) % cap;
        count--;
        return value;
    }

    const T& oldest() const {
        if (count == 0) throw std::runtime_error("the queue is empty");
        return items[front];
    }

    const T& newest() const {
        if (count == 0) throw std::runtime_error("the queue is empty");
        return items[(front + count - 1) % cap];
    }

    // everything, newest first, the way the activity feed shows it. O(n)
    std::vector<T> newestFirst() const {
        std::vector<T> out;
        for (int i = count - 1; i >= 0; i--) out.push_back(items[(front + i) % cap]);
        return out;
    }

    int size() const { return count; }
    int capacity() const { return cap; }
    bool empty() const { return count == 0; }
    bool full() const { return count == cap; }
};
