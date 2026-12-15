#pragma once
#include <string>
#include <vector>
#include <stdexcept>

const int START_BUCKETS=8;     // how many buckets a new map has
const double MAX_LOAD=0.75;    // more keys than 0.75 per bucket and it grows

// a hash map: finds the value for a key in about O(1), however many keys there are.
// a hash function turns the key into a bucket number, and each bucket is a linked list
// (a chain) of the keys that landed there. two keys landing in the same bucket is
// a collision, and the chain just gets one node longer (that's called chaining).
// keys divided by buckets is the load factor. once it goes past 0.75 the map doubles
// its buckets and puts every key into its new bucket, so the chains stay short.
//
//   bucket 0: nullptr
//   bucket 1: [ "mano" | 9 ] -> [ "chai" | 4 ] -> nullptr      (a collision)
//   bucket 2: [ "biscuit" | 2 ] -> nullptr
//   ...
template <typename K,typename V>
class HashMap {
private:
    struct Node {
        K key;
        V value;
        Node* next;   // the next node in the same bucket
    };

    std::vector<Node*> buckets;   // buckets[i] = the first node in bucket i, or nullptr
    int count;                    // how many keys are in

    // the hash for text keys. it goes through the characters doing h=h*31+character,
    // so "abc" and "cab" come out different (each character gets multiplied by 31
    // a different number of times). the % on every step keeps h small
    int hashOf(std::string key) {
        long long h=0;
        int n=(int)buckets.size();
        for (int i=0; i<(int)key.size(); i++) {
            int c=(unsigned char)key[i];   // so letters like é don't come out negative
            h=(h*31+c)%n;
        }
        return (int)h;
    }

    // the hash for number keys, like cat ids. ids go up by one each time, so % on its own spreads them out
    int hashOf(int key) {
        int n=(int)buckets.size();
        int h=key%n;
        if (h<0) {
            h=h+n;   // in c++, % of a negative number comes out negative
        }
        return h;
    }

    // the node holding key, or nullptr if it isn't in
    Node* findNode(K key) {
        Node* temp=buckets[hashOf(key)];
        while (temp!=nullptr) {
            if (temp->key==key) {
                return temp;
            }
            temp=temp->next;
        }
        return nullptr;
    }

    // doubles the buckets and moves every node into its new bucket, O(n).
    // the nodes themselves stay where they are in memory, only their next pointers change
    void grow() {
        std::vector<Node*> old=buckets;
        buckets.clear();
        buckets.resize(old.size()*2,nullptr);
        for (int i=0; i<(int)old.size(); i++) {
            Node* temp=old[i];
            while (temp!=nullptr) {
                Node* next=temp->next;     // remember it before temp->next changes
                int b=hashOf(temp->key);   // its bucket now that there are more of them
                temp->next=buckets[b];     // goes at the front of its new chain
                buckets[b]=temp;
                temp=next;
            }
        }
    }

    void deleteAllNodes() {
        for (int i=0; i<(int)buckets.size(); i++) {
            Node* temp=buckets[i];
            while (temp!=nullptr) {
                Node* next=temp->next;
                delete temp;
                temp=next;
            }
            buckets[i]=nullptr;
        }
        count=0;
    }

    // gives this map new nodes with the same keys and values as other, chain by chain.
    // it has the same number of buckets, so every key lands in the same bucket as before.
    // this map has to be empty first
    void copyFrom(const HashMap& other) {
        buckets.clear();
        buckets.resize(other.buckets.size(),nullptr);
        for (int i=0; i<(int)other.buckets.size(); i++) {
            Node* temp=other.buckets[i];   // walks along other's chain
            Node* current=nullptr;         // the last node we made in this chain
            while (temp!=nullptr) {
                Node* newNode=new Node;
                newNode->key=temp->key;
                newNode->value=temp->value;
                newNode->next=nullptr;
                if (current==nullptr) {
                    buckets[i]=newNode;    // first one in this bucket
                }
                else {
                    current->next=newNode;
                }
                current=newNode;
                temp=temp->next;
            }
        }
        count=other.count;
    }

public:
    HashMap() {
        buckets.resize(START_BUCKETS,nullptr);
        count=0;
    }

    // deep copy: every chain gets copied node by node, so the two maps don't share any memory
    HashMap(const HashMap& other) {
        count=0;
        copyFrom(other);
    }

    // a=b has to deep copy too. a=a has to leave a alone
    HashMap& operator=(const HashMap& other) {
        if (this==&other) {
            return *this;
        }
        deleteAllNodes();
        copyFrom(other);
        return *this;
    }

    ~HashMap() {
        deleteAllNodes();
    }

    // adds the key, or changes its value if it's already in. about O(1)
    void put(K key,V value) {
        Node* existing=findNode(key);
        if (existing!=nullptr) {
            existing->value=value;
            return;
        }
        int b=hashOf(key);
        Node* newNode=new Node;
        newNode->key=key;
        newNode->value=value;
        newNode->next=buckets[b];   // new keys go at the front of the chain, O(1)
        buckets[b]=newNode;
        count++;
        if (loadFactor()>MAX_LOAD) {
            grow();
        }
    }

    bool contains(K key) {
        return findNode(key)!=nullptr;
    }

    // throws if the key isn't in
    V get(K key) {
        Node* n=findNode(key);
        if (n==nullptr) {
            throw std::runtime_error("that key isn't in the map");
        }
        return n->value;
    }

    // a pointer to the value inside the map, so it can be changed in place, or nullptr if the key isn't in.
    // the nodes don't move when the map grows, so the pointer stays good until that key is removed
    V* find(K key) {
        Node* n=findNode(key);
        if (n==nullptr) {
            return nullptr;
        }
        return &(n->value);
    }

    // takes the key out. false if it wasn't in. about O(1)
    bool remove(K key) {
        int b=hashOf(key);
        Node* previous=nullptr;
        Node* current=buckets[b];
        while (current!=nullptr) {
            if (current->key==key) {
                if (previous==nullptr) {
                    buckets[b]=current->next;   // it was the first in its chain
                }
                else {
                    previous->next=current->next;
                }
                delete current;
                count--;
                return true;
            }
            previous=current;
            current=current->next;
        }
        return false;
    }

    // every key, in no particular order (bucket by bucket)
    std::vector<K> keys() {
        std::vector<K> list;
        for (int i=0; i<(int)buckets.size(); i++) {
            Node* temp=buckets[i];
            while (temp!=nullptr) {
                list.push_back(temp->key);
                temp=temp->next;
            }
        }
        return list;
    }

    // empties the map and goes back to 8 buckets
    void clear() {
        deleteAllNodes();
        buckets.clear();
        buckets.resize(START_BUCKETS,nullptr);
    }

    int size() {
        return count;
    }

    bool empty() {
        return count==0;
    }

    int bucketCount() {
        return (int)buckets.size();
    }

    double loadFactor() {
        return (double)count/(int)buckets.size();
    }

    // how many nodes are in the longest chain. small means the hash spreads the keys out well
    int longestChain() {
        int longest=0;
        for (int i=0; i<(int)buckets.size(); i++) {
            int length=0;
            Node* temp=buckets[i];
            while (temp!=nullptr) {
                length++;
                temp=temp->next;
            }
            if (length>longest) {
                longest=length;
            }
        }
        return longest;
    }
};
