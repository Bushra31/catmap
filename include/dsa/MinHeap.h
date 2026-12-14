#pragma once
#include <vector>
#include <stdexcept>

// a min heap: pop() always gives back the item with the smallest key.
// it's kept in an array level by level, so for the item at index i:
//   left child = 2*i+1, right child = 2*i+2, parent = (i-1)/2
// the hungry list uses one (key = when the cat was last fed) and so does dijkstra
template <typename T>
class MinHeap {
private:
    struct Entry {
        T item;
        long long key;
    };

    std::vector<Entry> heap;

    void swapEntries(int i,int j) {
        Entry temp=heap[i];
        heap[i]=heap[j];
        heap[j]=temp;
    }

    // moves the entry at i up while it's smaller than its parent
    void heapifyUp(int i) {
        while (i>0) {
            int parent=(i-1)/2;
            if (heap[i].key>=heap[parent].key) {
                break;
            }
            swapEntries(i,parent);
            i=parent;
        }
    }

    // moves the entry at i down while one of its children is smaller than it
    void heapifyDown(int i) {
        int n=(int)heap.size();
        while (true) {
            int left=2*i+1;
            int right=2*i+2;
            int smallest=i;
            if (left<n&&heap[left].key<heap[smallest].key) {
                smallest=left;
            }
            if (right<n&&heap[right].key<heap[smallest].key) {
                smallest=right;
            }
            if (smallest==i) {
                break;   // both children are bigger, so it's in the right place
            }
            swapEntries(i,smallest);
            i=smallest;
        }
    }

public:
    void push(T item,long long key) {
        Entry e;
        e.item=item;
        e.key=key;
        heap.push_back(e);
        heapifyUp((int)heap.size()-1);
    }

    T pop() {
        if (heap.size()==0) {
            throw std::runtime_error("pop from an empty heap");
        }
        T smallest=heap[0].item;
        heap[0]=heap[heap.size()-1];   // the last entry goes to the top
        heap.pop_back();
        if (heap.size()>0) {
            heapifyDown(0);              // then sinks to where it belongs
        }
        return smallest;
    }

    T peek() {
        if (heap.size()==0) {
            throw std::runtime_error("peek at an empty heap");
        }
        return heap[0].item;
    }

    long long peekKey() {
        if (heap.size()==0) {
            throw std::runtime_error("peek at an empty heap");
        }
        return heap[0].key;
    }

    // makes the heap out of a whole list at once. starting from the last parent
    // and heapifying down to the root is O(n), quicker than n pushes
    void buildFrom(std::vector<T> items,std::vector<long long> keys) {
        if (items.size()!=keys.size()) {
            throw std::runtime_error("buildFrom needs one key per item");
        }
        heap.clear();
        for (int i=0; i<(int)items.size(); i++) {
            Entry e;
            e.item=items[i];
            e.key=keys[i];
            heap.push_back(e);
        }
        for (int i=(int)heap.size()/2-1; i>=0; i--) {
            heapifyDown(i);
        }
    }

    int size() {
        return (int)heap.size();
    }

    bool empty() {
        return heap.size()==0;
    }
};
