#pragma once
#include <vector>
#include <stdexcept>

// A min-heap: pop() always returns the item with the smallest key.
// Stored as an array, level by level: the children of i are 2i+1 and 2i+2,
// and the parent of i is (i-1)/2.
template <typename T>
class MinHeap {
    struct Entry { T item; long long key; };
    std::vector<Entry> a;

    void swapAt(int i, int j) { Entry t = a[i]; a[i] = a[j]; a[j] = t; }

    // Move a[i] up while it is smaller than its parent.
    void siftUp(int i) {
        while (i > 0) {
            int parent = (i - 1) / 2;
            if (a[i].key >= a[parent].key) break;
            swapAt(i, parent);
            i = parent;
        }
    }

    // Move a[i] down while one of its children is smaller than it.
    void siftDown(int i) {
        int n = (int)a.size();
        while (true) {
            int left = 2 * i + 1;
            int right = 2 * i + 2;
            int smallest = i;
            if (left < n && a[left].key < a[smallest].key) smallest = left;
            if (right < n && a[right].key < a[smallest].key) smallest = right;
            if (smallest == i) break;
            swapAt(i, smallest);
            i = smallest;
        }
    }

public:
    void push(const T& item, long long key) {
        a.push_back({ item, key });
        siftUp((int)a.size() - 1);
    }

    T pop() {
        if (a.empty()) throw std::runtime_error("pop from an empty heap");
        T top = a[0].item;
        a[0] = a.back();
        a.pop_back();
        if (!a.empty()) siftDown(0);
        return top;
    }

    const T& peek() const {
        if (a.empty()) throw std::runtime_error("peek at an empty heap");
        return a[0].item;
    }

    long long peekKey() const {
        if (a.empty()) throw std::runtime_error("peek at an empty heap");
        return a[0].key;
    }

    // Builds the heap from many items at once in O(n) ("heapify").
    void buildFrom(const std::vector<T>& items, const std::vector<long long>& keys) {
        if (items.size() != keys.size())   // every item needs exactly one key
            throw std::runtime_error("buildFrom needs one key per item");
        a.clear();
        for (size_t i = 0; i < items.size(); i++) a.push_back({ items[i], keys[i] });
        for (int i = (int)a.size() / 2 - 1; i >= 0; i--) siftDown(i);
    }

    int size() const { return (int)a.size(); }
    bool empty() const { return a.empty(); }
};