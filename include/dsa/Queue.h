#pragma once
#include <vector>
#include <stdexcept>

// a circular queue: a fixed size array where the front and back go round and round.
// the activity feed keeps the last 10 things that happened in one of these.
// when it's full, a new item pushes the oldest one out, so it never grows past its capacity.
//
//   capacity 4, after pushing a b c d e:   [ e | b | c | d ]
//                                            ^back ^front (oldest)
template <typename T>
class CircularQueue {
private:
    T* items;      // the array, made once in the constructor
    int cap;
    int front;     // index of the oldest item
    int count;

public:
    CircularQueue(int capacity) {
        if (capacity<=0) {
            throw std::runtime_error("capacity must be at least 1");
        }
        cap=capacity;
        items=new T[cap];
        front=0;
        count=0;
    }

    // deep copy: its own new array with the same items in it
    CircularQueue(const CircularQueue& other) {
        cap=other.cap;
        items=new T[cap];
        for (int i=0; i<cap; i++) {
            items[i]=other.items[i];
        }
        front=other.front;
        count=other.count;
    }

    ~CircularQueue() {
        delete[] items;
    }

    // adds at the back. if it's full the oldest item drops off the front first. O(1)
    void push(T value) {
        if (count==cap) {
            front=(front+1)%cap;
            count--;
        }
        int back=(front+count)%cap;
        items[back]=value;
        count++;
    }

    // takes the oldest item off the front. O(1)
    T pop() {
        if (count==0) {
            throw std::runtime_error("pop from an empty queue");
        }
        T value=items[front];
        front=(front+1)%cap;
        count--;
        return value;
    }

    T oldest() {
        if (count==0) {
            throw std::runtime_error("the queue is empty");
        }
        return items[front];
    }

    T newest() {
        if (count==0) {
            throw std::runtime_error("the queue is empty");
        }
        int back=(front+count-1)%cap;
        return items[back];
    }

    // everything, newest first, the way the activity feed shows it. O(n)
    std::vector<T> newestFirst() {
        std::vector<T> list;
        for (int i=count-1; i>=0; i--) {
            int index=(front+i)%cap;
            list.push_back(items[index]);
        }
        return list;
    }

    int size() {
        return count;
    }

    int capacity() {
        return cap;
    }

    bool empty() {
        return count==0;
    }

    bool full() {
        return count==cap;
    }
};
