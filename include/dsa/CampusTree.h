#pragma once
#include <string>
#include <vector>
#include <stdexcept>

// a general tree: campus -> areas -> places.
// a node can have any number of children, so each node points to its first child
// and its next sibling (first-child, next-sibling). that way two pointers are enough.
//
//        NUST
//         |
//      Hostels ----> Food ----> ...       (siblings)
//         |           |
//       Amna ->...  Fresh -> VC           (children)
class CampusTree {
private:
    struct Node {
        int id=0;
        std::string name;
        int ownCats=0;                  // cats living right here (only places have them)
        Node* parent=nullptr;
        Node* firstChild=nullptr;
        Node* lastChild=nullptr;        // so add() can put a new child at the end in O(1)
        Node* nextSibling=nullptr;
    };

    std::vector<Node*> byId;   // byId[id] = that node, or nullptr. ids are small numbers
    Node* root;

    Node* findNode(int id) {
        if (id<0||id>=(int)byId.size()||byId[id]==nullptr) {
            throw std::runtime_error("no tree node with id "+std::to_string(id));
        }
        return byId[id];
    }

    // recursion: a node's total is its own cats plus the total of each child
    int countCats(Node* n) {
        int total=n->ownCats;
        Node* child=n->firstChild;
        while (child!=nullptr) {
            total=total+countCats(child);
            child=child->nextSibling;
        }
        return total;
    }

public:
    CampusTree() {
        root=nullptr;
    }

    ~CampusTree() {
        // every node is in byId exactly once, so deleting them from there frees the whole tree
        for (int i=0; i<(int)byId.size(); i++) {
            delete byId[i];
        }
    }

    // parentId -1 means this is the root (the campus itself)
    void add(int id,int parentId,std::string name) {
        if (id<0) {
            throw std::runtime_error("ids must be 0 or more");
        }
        if (contains(id)) {
            throw std::runtime_error("id already used: "+std::to_string(id));
        }
        Node* parent=nullptr;
        if (parentId==-1) {
            if (root!=nullptr) {
                throw std::runtime_error("the tree already has a root");
            }
        }
        else {
            parent=findNode(parentId);   // throws if the parent isn't there
        }

        if (id>=(int)byId.size()) {
            byId.resize(id+1,nullptr);
        }
        Node* newNode=new Node;
        newNode->id=id;
        newNode->name=name;
        byId[id]=newNode;

        if (parent==nullptr) {
            root=newNode;
            return;
        }
        newNode->parent=parent;
        if (parent->firstChild==nullptr) {
            parent->firstChild=newNode;               // its first child
        }
        else {
            parent->lastChild->nextSibling=newNode;   // goes after the last one
        }
        parent->lastChild=newNode;
    }

    bool contains(int id) {
        if (id<0||id>=(int)byId.size()) {
            return false;
        }
        return byId[id]!=nullptr;
    }

    int rootId() {
        if (root==nullptr) {
            throw std::runtime_error("the tree is empty");
        }
        return root->id;
    }

    std::string name(int id) {
        return findNode(id)->name;
    }

    // -1 for the root
    int parentOf(int id) {
        Node* n=findNode(id);
        if (n->parent==nullptr) {
            return -1;
        }
        return n->parent->id;
    }

    std::vector<int> children(int id) {
        std::vector<int> ids;
        Node* child=findNode(id)->firstChild;
        while (child!=nullptr) {
            ids.push_back(child->id);
            child=child->nextSibling;
        }
        return ids;
    }

    // from this node up to the root, like place -> area -> campus
    std::vector<int> pathToRoot(int id) {
        std::vector<int> ids;
        Node* temp=findNode(id);
        while (temp!=nullptr) {
            ids.push_back(temp->id);
            temp=temp->parent;
        }
        return ids;
    }

    // +1 when a cat joins a place, -1 when it leaves
    void addCats(int id,int change) {
        Node* n=findNode(id);
        n->ownCats=n->ownCats+change;
    }

    // all the cats in this part of campus
    int totalBelow(int id) {
        return countCats(findNode(id));
    }
};
