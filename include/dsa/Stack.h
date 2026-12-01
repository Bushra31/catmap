#pragma once
#include <stdexcept>

// A stack: last in, first out. Built from linked nodes,
// so push and pop both happen at the top in O(1).
template <typename T>
class Stack {
    struct Node {
        T value;
        Node* next;   // the node below this one
    };
    Node* topNode = nullptr;
    int count = 0;

public:
    Stack() = default;
    Stack(const Stack&) = delete;             // copying would share nodes,
    Stack& operator=(const Stack&) = delete;  // so it is switched off

    ~Stack() {
        while (topNode != nullptr) {
            Node* old = topNode;
            topNode = topNode->next;
            delete old;
        }
    }

    void push(const T& value) {
        topNode = new Node{ value, topNode };
        count++;
    }

    T pop() {
        if (topNode == nullptr) throw std::runtime_error("pop from an empty stack");
        Node* old = topNode;
        T value = old->value;
        topNode = old->next;
        delete old;
        count--;
        return value;
    }

    const T& top() const {
        if (topNode == nullptr) throw std::runtime_error("top of an empty stack");
        return topNode->value;
    }

    bool empty() const { return topNode == nullptr; }
    int size() const { return count; }
};