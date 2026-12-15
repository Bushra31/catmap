#pragma once
#include <string>
#include <vector>
#include <stdexcept>

// a singly linked list: every node holds one value and points to the next node.
// head is the first node and tail is the last one, so adding at either end is O(1).
// each cat's timeline is one of these, newest first:
//
//   head                                    tail
//    |                                       |
//   [ fed ] -> [ seen at VC ] -> [ registered ] -> nullptr
template <typename T>
class LinkedList {
private:
    struct Node {
        T data;
        Node* next;
    };

    Node* head;
    Node* tail;
    int count;

    // gives this list new nodes with the same values as other, in the same order.
    // the copy constructor and = both use it, and this list has to be empty first
    void copyFrom(const LinkedList& other) {
        if (other.head==nullptr) {
            return;
        }
        Node* temp=other.head;     // walks along other's nodes
        head=new Node;
        head->data=temp->data;
        head->next=nullptr;
        Node* current=head;        // the last node we made
        temp=temp->next;
        while (temp!=nullptr) {
            current->next=new Node;
            current=current->next;
            current->data=temp->data;
            current->next=nullptr;
            temp=temp->next;
        }
        tail=current;
        count=other.count;
    }

    // the node at a position, 0 is the head. O(n) because we have to walk to it
    Node* nodeAt(int pos) {
        if (pos<0||pos>=count) {
            throw std::runtime_error("no position "+std::to_string(pos)+" in the list");
        }
        Node* temp=head;
        for (int i=0; i<pos; i++) {
            temp=temp->next;
        }
        return temp;
    }

    // takes out the node right after previous. there has to be one
    void deleteAfter(Node* previous) {
        Node* temp=previous->next;
        previous->next=temp->next;
        if (temp==tail) {
            tail=previous;   // we took the last node off, so previous is the last one now
        }
        delete temp;
        count--;
    }

public:
    LinkedList() {
        head=nullptr;
        tail=nullptr;
        count=0;
    }

    // deep copy: new nodes with the same values, so the two lists don't share any memory
    LinkedList(const LinkedList& other) {
        head=nullptr;
        tail=nullptr;
        count=0;
        copyFrom(other);
    }

    // a=b has to deep copy too, or a and b would point at the same nodes
    // and both destructors would delete them. a=a has to leave a alone
    LinkedList& operator=(const LinkedList& other) {
        if (this==&other) {
            return *this;
        }
        clear();
        copyFrom(other);
        return *this;
    }

    ~LinkedList() {
        clear();
    }

    // O(1)
    void insertStart(T value) {
        Node* newNode=new Node;
        newNode->data=value;
        newNode->next=head;
        head=newNode;
        if (tail==nullptr) {
            tail=newNode;   // the list was empty, so the new node is the last one too
        }
        count++;
    }

    // O(1), because tail already points at the last node
    void insertEnd(T value) {
        Node* newNode=new Node;
        newNode->data=value;
        newNode->next=nullptr;
        if (head==nullptr) {
            head=newNode;
        }
        else {
            tail->next=newNode;
        }
        tail=newNode;
        count++;
    }

    // pos 0 puts it first, pos size() puts it last. O(n)
    void insertAtPos(int pos,T value) {
        if (pos<0||pos>count) {
            throw std::runtime_error("can't insert at position "+std::to_string(pos));
        }
        if (pos==0) {
            insertStart(value);
            return;
        }
        if (pos==count) {
            insertEnd(value);
            return;
        }
        Node* previous=nodeAt(pos-1);   // the node that comes just before the new one
        Node* newNode=new Node;
        newNode->data=value;
        newNode->next=previous->next;
        previous->next=newNode;
        count++;
    }

    // O(1)
    void deleteStart() {
        if (head==nullptr) {
            throw std::runtime_error("delete from an empty list");
        }
        Node* temp=head;
        head=head->next;
        if (head==nullptr) {
            tail=nullptr;   // that was the only node
        }
        delete temp;
        count--;
    }

    // O(n): even with tail we have to walk to the node before it, to set its next to nullptr
    void deleteEnd() {
        if (head==nullptr) {
            throw std::runtime_error("delete from an empty list");
        }
        if (head->next==nullptr) {
            deleteStart();   // only one node
            return;
        }
        Node* temp=head;
        while (temp->next!=tail) {
            temp=temp->next;
        }
        deleteAfter(temp);
    }

    // O(n)
    void deleteAtPos(int pos) {
        if (pos<0||pos>=count) {
            throw std::runtime_error("no position "+std::to_string(pos)+" in the list");
        }
        if (pos==0) {
            deleteStart();
            return;
        }
        deleteAfter(nodeAt(pos-1));
    }

    // takes out the first node holding value. false if it isn't in the list. O(n)
    bool remove(T value) {
        if (head==nullptr) {
            return false;
        }
        if (head->data==value) {
            deleteStart();
            return true;
        }
        Node* previous=head;
        while (previous->next!=nullptr) {
            if (previous->next->data==value) {
                deleteAfter(previous);
                return true;
            }
            previous=previous->next;
        }
        return false;
    }

    T front() {
        if (head==nullptr) {
            throw std::runtime_error("the list is empty");
        }
        return head->data;
    }

    T back() {
        if (tail==nullptr) {
            throw std::runtime_error("the list is empty");
        }
        return tail->data;
    }

    // O(n)
    T get(int pos) {
        return nodeAt(pos)->data;
    }

    // O(n)
    void set(int pos,T value) {
        nodeAt(pos)->data=value;
    }

    // where value first shows up, or -1 if it's not in the list. O(n)
    int indexOf(T value) {
        Node* temp=head;
        int pos=0;
        while (temp!=nullptr) {
            if (temp->data==value) {
                return pos;
            }
            temp=temp->next;
            pos++;
        }
        return -1;
    }

    bool contains(T value) {
        return indexOf(value)!=-1;
    }

    int size() {
        return count;
    }

    bool empty() {
        return head==nullptr;
    }

    // deletes every node
    void clear() {
        while (head!=nullptr) {
            Node* temp=head;
            head=head->next;
            delete temp;
        }
        tail=nullptr;
        count=0;
    }

    // the values from head to tail in a plain array, for handing to the pages
    std::vector<T> toVector() {
        std::vector<T> list;
        Node* temp=head;
        while (temp!=nullptr) {
            list.push_back(temp->data);
            temp=temp->next;
        }
        return list;
    }
};
