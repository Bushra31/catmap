#pragma once
#include <stdexcept>

// a stack: last in, first out.
// it's a linked list where we only add and remove at the top, so push and pop are both O(1).
// the BST uses one to walk the tree in order without recursion
template <typename T>
class Stack {
private:
    struct Node {
        T data;
        Node* next;   // the node under this one
    };

    Node* topNode;
    int count;

public:
    Stack() {
        topNode=nullptr;
        count=0;
    }

    // deep copy: new nodes with the same values in the same order,
    // so the two stacks don't share any memory
    Stack(const Stack& other) {
        topNode=nullptr;
        count=0;
        if (other.topNode==nullptr) {
            return;
        }
        topNode=new Node;
        topNode->data=other.topNode->data;
        topNode->next=nullptr;
        Node* current=topNode;            // the last node we made
        Node* temp=other.topNode->next;   // the next node to copy
        while (temp!=nullptr) {
            current->next=new Node;
            current=current->next;
            current->data=temp->data;
            current->next=nullptr;
            temp=temp->next;
        }
        count=other.count;
    }

    ~Stack() {
        while (topNode!=nullptr) {
            Node* temp=topNode;
            topNode=topNode->next;
            delete temp;
        }
    }

    void push(T value) {
        Node* newNode=new Node;
        newNode->data=value;
        newNode->next=topNode;
        topNode=newNode;
        count++;
    }

    T pop() {
        if (topNode==nullptr) {
            throw std::runtime_error("pop from an empty stack");
        }
        Node* temp=topNode;
        T value=temp->data;
        topNode=topNode->next;
        delete temp;
        count--;
        return value;
    }

    // looks at the top without taking it off
    T top() {
        if (topNode==nullptr) {
            throw std::runtime_error("top of an empty stack");
        }
        return topNode->data;
    }

    bool empty() {
        return topNode==nullptr;
    }

    int size() {
        return count;
    }
};
