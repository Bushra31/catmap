#pragma once
#include <string>
#include <vector>
#include <stdexcept>

// A general tree: campus -> areas -> zones.
// Each node points to its first child and its next sibling, so a node can have
// any number of children using just two pointers ("first-child, next-sibling").
class CampusTree {
    struct Node {
        int id;
        std::string name;
        int ownCats = 0;              // cats living directly here (zones)
        Node* parent = nullptr;
        Node* firstChild = nullptr;
        Node* lastChild = nullptr;    // lets add() append in O(1), keeping order
        Node* nextSibling = nullptr;
    };
    std::vector<Node*> byId;          // byId[id] = that node, or nullptr
    Node* root = nullptr;

    Node* find(int id) const {
        if (id < 0 || id >= (int)byId.size() || byId[id] == nullptr)
            throw std::runtime_error("no tree node with id " + std::to_string(id));
        return byId[id];
    }

    // Recursive: a node's total is its own cats plus each child's total.
    int totalBelow(const Node* n) const {
        int total = n->ownCats;
        for (Node* c = n->firstChild; c != nullptr; c = c->nextSibling)
            total += totalBelow(c);
        return total;
    }

public:
    CampusTree() = default;
    CampusTree(const CampusTree&) = delete;
    CampusTree& operator=(const CampusTree&) = delete;

    ~CampusTree() {
        for (Node* n : byId) delete n;   // each node is stored exactly once
    }

    // parentId = -1 adds the root (the campus itself).
    void add(int id, int parentId, const std::string& name) {
        if (id < 0) throw std::runtime_error("ids must be 0 or more");
        if (id < (int)byId.size() && byId[id] != nullptr)
            throw std::runtime_error("id already used: " + std::to_string(id));
        Node* p = nullptr;
        if (parentId == -1) {
            if (root != nullptr) throw std::runtime_error("the tree already has a root");
        }
        else {
            p = find(parentId);          // check the parent before allocating
        }
        if (id >= (int)byId.size()) byId.resize(id + 1, nullptr);
        Node* n = new Node{ id, name };
        if (p == nullptr) {
            root = n;
        }
        else {
            n->parent = p;
            if (p->firstChild == nullptr) p->firstChild = n;
            else p->lastChild->nextSibling = n;
            p->lastChild = n;
        }
        byId[id] = n;
    }

    bool contains(int id) const {
        return id >= 0 && id < (int)byId.size() && byId[id] != nullptr;
    }

    int rootId() const {
        if (root == nullptr) throw std::runtime_error("the tree is empty");
        return root->id;
    }

    std::string name(int id) const { return find(id)->name; }

    int parentOf(int id) const {
        Node* n = find(id);
        return n->parent == nullptr ? -1 : n->parent->id;
    }

    std::vector<int> children(int id) const {
        std::vector<int> ids;
        for (Node* c = find(id)->firstChild; c != nullptr; c = c->nextSibling)
            ids.push_back(c->id);
        return ids;
    }

    // The ids from this node up to the root, e.g. zone -> area -> campus.
    std::vector<int> pathToRoot(int id) const {
        std::vector<int> ids;
        for (Node* n = find(id); n != nullptr; n = n->parent) ids.push_back(n->id);
        return ids;
    }

    // Called when a cat joins (+1) or leaves (-1) a zone.
    void addCats(int id, int delta) { find(id)->ownCats += delta; }

    int totalBelow(int id) const { return totalBelow(find(id)); }
};