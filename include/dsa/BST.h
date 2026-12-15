#pragma once
#include <vector>
#include <utility>
#include <stdexcept>
#include "dsa/Stack.h"

// a binary search tree. every node has a key, and everything in its left subtree is smaller,
// while everything in its right subtree is bigger or the same.
// so finding a key only goes down one path: smaller, go left. bigger, go right.
// that's O(h) steps, where h is the height. h is about log n when the tree is bushy,
// but it's n if the keys came in already sorted (then the tree is really a linked list).
//
// the search uses one with cat names (in lowercase) as the keys and cat ids as the values.
// two cats can have the same name, so an equal key goes to the right.
// an in-order walk (left subtree, then the node, then the right subtree) gives the names A to Z.
//
//              mano
//            /      \        smaller names go left,
//        chai        tom
//       /    \               bigger ones go right
//  biscuit   ginger
//
// nothing in here uses recursion. the walks keep the nodes they still have to visit
// on a stack instead, so even a very tall tree can't overflow the call stack
template <typename K,typename V>
class BST {
private:
    struct Node {
        K key;
        V value;
        Node* left;
        Node* right;
    };

    Node* root;
    int count;

    // the in-order walk. go left as far as we can, pushing every node we pass onto the stack.
    // the top of the stack is then the smallest node we haven't visited yet, so pop it,
    // visit it, and do the same again starting from its right child
    void walkInOrder(std::vector<K>& keys,std::vector<V>& values) {
        Stack<Node*> waiting;
        Node* current=root;
        while (current!=nullptr||!waiting.empty()) {
            while (current!=nullptr) {
                waiting.push(current);
                current=current->left;
            }
            current=waiting.pop();
            keys.push_back(current->key);
            values.push_back(current->value);
            current=current->right;
        }
    }

    // puts every node of other into this tree, a parent always before its children.
    // each key then goes down the same path it took in other, so the copy has exactly
    // the same shape. this tree has to be empty first
    void copyFrom(const BST& other) {
        if (other.root==nullptr) {
            return;
        }
        Stack<Node*> waiting;
        waiting.push(other.root);
        while (!waiting.empty()) {
            Node* temp=waiting.pop();
            insert(temp->key,temp->value);
            if (temp->right!=nullptr) {
                waiting.push(temp->right);   // right goes on first,
            }
            if (temp->left!=nullptr) {
                waiting.push(temp->left);    // so left comes off first
            }
        }
    }

public:
    BST() {
        root=nullptr;
        count=0;
    }

    // deep copy: new nodes with the same keys and values, in the same shape
    BST(const BST& other) {
        root=nullptr;
        count=0;
        copyFrom(other);
    }

    // a=b has to deep copy too. a=a has to leave a alone
    BST& operator=(const BST& other) {
        if (this==&other) {
            return *this;
        }
        clear();
        copyFrom(other);
        return *this;
    }

    ~BST() {
        clear();
    }

    // walks down from the root to an empty spot and hangs a new leaf there. O(h)
    void insert(K key,V value) {
        Node* newNode=new Node;
        newNode->key=key;
        newNode->value=value;
        newNode->left=nullptr;
        newNode->right=nullptr;
        count++;
        if (root==nullptr) {
            root=newNode;
            return;
        }
        Node* current=root;
        while (true) {
            if (key<current->key) {
                if (current->left==nullptr) {
                    current->left=newNode;
                    return;
                }
                current=current->left;
            }
            else {   // bigger or the same goes right
                if (current->right==nullptr) {
                    current->right=newNode;
                    return;
                }
                current=current->right;
            }
        }
    }

    // true if any node has this key. O(h)
    bool contains(K key) {
        Node* current=root;
        while (current!=nullptr) {
            if (key==current->key) {
                return true;
            }
            if (key<current->key) {
                current=current->left;
            }
            else {
                current=current->right;
            }
        }
        return false;
    }

    // the value of the node with this key that's nearest the root. throws if there isn't one
    V get(K key) {
        Node* current=root;
        while (current!=nullptr) {
            if (key==current->key) {
                return current->value;
            }
            if (key<current->key) {
                current=current->left;
            }
            else {
                current=current->right;
            }
        }
        throw std::runtime_error("that key isn't in the tree");
    }

    // the values of every node with this key, nearest the root first.
    // equal keys always go right, so they're all on one path down: when we find one, keep going right
    std::vector<V> findAll(K key) {
        std::vector<V> values;
        Node* current=root;
        while (current!=nullptr) {
            if (key<current->key) {
                current=current->left;
            }
            else {
                if (key==current->key) {
                    values.push_back(current->value);
                }
                current=current->right;
            }
        }
        return values;
    }

    // takes out the node with this key and this value (two cats can share a name, so the id says which one).
    // false if there isn't one. O(h). the three cases:
    //   no children: the parent just stops pointing at it
    //   one child: the parent points straight at that child instead
    //   two children: copy the smallest node of its right subtree (the in-order successor) into it,
    //                 then take that successor out instead. it has no left child, so it's one of the first two cases
    bool remove(K key,V value) {
        Node* parent=nullptr;
        Node* current=root;
        while (current!=nullptr) {
            if (key==current->key&&value==current->value) {
                break;
            }
            parent=current;
            if (key<current->key) {
                current=current->left;
            }
            else {
                current=current->right;
            }
        }
        if (current==nullptr) {
            return false;   // no node with that key and value
        }

        if (current->left!=nullptr&&current->right!=nullptr) {
            Node* successorParent=current;
            Node* successor=current->right;
            while (successor->left!=nullptr) {
                successorParent=successor;
                successor=successor->left;
            }
            current->key=successor->key;
            current->value=successor->value;
            parent=successorParent;   // now take the successor out instead
            current=successor;
        }

        // current has one child or none now
        Node* child=current->left;
        if (child==nullptr) {
            child=current->right;
        }
        if (parent==nullptr) {
            root=child;   // we took out the root
        }
        else if (parent->left==current) {
            parent->left=child;
        }
        else {
            parent->right=child;
        }
        delete current;
        count--;
        return true;
    }

    // the keys smallest first, so names come out A to Z. O(n)
    std::vector<K> inOrderKeys() {
        std::vector<K> keys;
        std::vector<V> values;
        walkInOrder(keys,values);
        return keys;
    }

    // the values in the same order as inOrderKeys, so cat ids sorted by the cat's name. O(n)
    std::vector<V> inOrderValues() {
        std::vector<K> keys;
        std::vector<V> values;
        walkInOrder(keys,values);
        return values;
    }

    // node, then left subtree, then right subtree. two trees with the same pre-order have the same shape
    std::vector<K> preOrderKeys() {
        std::vector<K> keys;
        if (root==nullptr) {
            return keys;
        }
        Stack<Node*> waiting;
        waiting.push(root);
        while (!waiting.empty()) {
            Node* temp=waiting.pop();
            keys.push_back(temp->key);
            if (temp->right!=nullptr) {
                waiting.push(temp->right);
            }
            if (temp->left!=nullptr) {
                waiting.push(temp->left);
            }
        }
        return keys;
    }

    // how many levels the tree has, so one node is 1 and an empty tree is 0.
    // every node goes on the stack with its depth, and we keep the biggest depth we see
    int height() {
        if (root==nullptr) {
            return 0;
        }
        int tallest=0;
        Stack<std::pair<Node*,int>> waiting;
        waiting.push(std::pair<Node*,int>(root,1));
        while (!waiting.empty()) {
            std::pair<Node*,int> top=waiting.pop();
            Node* temp=top.first;
            int depth=top.second;
            if (depth>tallest) {
                tallest=depth;
            }
            if (temp->left!=nullptr) {
                waiting.push(std::pair<Node*,int>(temp->left,depth+1));
            }
            if (temp->right!=nullptr) {
                waiting.push(std::pair<Node*,int>(temp->right,depth+1));
            }
        }
        return tallest;
    }

    int size() {
        return count;
    }

    bool empty() {
        return root==nullptr;
    }

    // deletes every node: pop one, push its children, then delete it
    void clear() {
        if (root==nullptr) {
            return;
        }
        Stack<Node*> waiting;
        waiting.push(root);
        while (!waiting.empty()) {
            Node* temp=waiting.pop();
            if (temp->left!=nullptr) {
                waiting.push(temp->left);
            }
            if (temp->right!=nullptr) {
                waiting.push(temp->right);
            }
            delete temp;
        }
        root=nullptr;
        count=0;
    }
};
