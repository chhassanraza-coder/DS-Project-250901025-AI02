// avl_tree.h - INTERMEDIATE structure: self-balancing binary search tree ordered by key.
//   Invariant: for every node, |height(left) - height(right)| <= 1.
//   insert / find / erase: O(log n) worst case.   range query: O(log n + k), k = matches.
// Rotations restore the invariant. Four cases: LL, RR, LR, RL (see rebalance()).
#pragma once
#include <algorithm>
#include <cstdlib>
#include "data_structure.h"

using namespace std;

class AvlTree : public DataStructure {
    struct Node {
        Variant v;
        Node* left;
        Node* right;
        int height;          // height of the subtree rooted here (leaf = 1)
    };
    Node* root_ = nullptr;
    size_t n_ = 0;

    static int H(const Node* x) { return x ? x->height : 0; }
    static void update(Node* x) { x->height = 1 + max(H(x->left), H(x->right)); }
    static int balance(const Node* x) { return H(x->left) - H(x->right); }

    //        y                x
    //       / \              / \.
    //      x   C    --->    A   y
    //     / \                  / \.
    //    A   B                B   C
    Node* rotateRight(Node* y) {
        Node* x = y->left;
        y->left = x->right;
        x->right = y;
        update(y);           // y is now lower, update it FIRST
        update(x);
        ++aux_;
        return x;            // new root of this subtree
    }
    Node* rotateLeft(Node* x) {
        Node* y = x->right;
        x->right = y->left;
        y->left = x;
        update(x);
        update(y);
        ++aux_;
        return y;
    }

    // Restore the AVL property at x (its children are already valid AVL trees).
    Node* rebalance(Node* x) {
        update(x);
        int b = balance(x);
        if (b > 1) {                                   // left-heavy
            if (balance(x->left) < 0) x->left = rotateLeft(x->left);   // LR case: first fix the child
            return rotateRight(x);                     // LL case (or second half of LR)
        }
        if (b < -1) {                                  // right-heavy
            if (balance(x->right) > 0) x->right = rotateRight(x->right); // RL case
            return rotateLeft(x);                      // RR case (or second half of RL)
        }
        return x;
    }

    Node* insertAt(Node* x, const Variant& v, bool& inserted) {
        if (!x) { inserted = true; ++n_; return new Node{v, nullptr, nullptr, 1}; }
        ++steps_;
        if (v.key < x->v.key)      x->left  = insertAt(x->left, v, inserted);
        else if (v.key > x->v.key) x->right = insertAt(x->right, v, inserted);
        else { inserted = false; return x; }           // duplicate key
        return rebalance(x);
    }

    Node* eraseAt(Node* x, uint64_t key, bool& erased) {
        if (!x) return nullptr;
        ++steps_;
        if (key < x->v.key)      x->left  = eraseAt(x->left, key, erased);
        else if (key > x->v.key) x->right = eraseAt(x->right, key, erased);
        else {
            erased = true;
            if (!x->left || !x->right) {               // 0 or 1 child: splice the node out
                Node* child = x->left ? x->left : x->right;
                delete x;
                --n_;
                return child;
            }
            Node* succ = x->right;                     // 2 children: use in-order successor
            while (succ->left) { ++steps_; succ = succ->left; }
            x->v = succ->v;                            // copy successor's record up
            bool dummy = false;
            x->right = eraseAt(x->right, succ->v.key, dummy);   // remove the successor node
        }
        return rebalance(x);
    }

    void rangeAt(const Node* x, uint64_t lo, uint64_t hi, vector<Variant>* out, size_t& count) const {
        if (!x) return;
        ++steps_;
        if (lo < x->v.key) rangeAt(x->left, lo, hi, out, count);        // left subtree may hold keys >= lo
        if (x->v.key >= lo && x->v.key <= hi) { ++count; if (out) out->push_back(x->v); }
        if (hi > x->v.key) rangeAt(x->right, lo, hi, out, count);       // right subtree may hold keys <= hi
    }

    static void destroy(Node* x) {
        if (!x) return;
        destroy(x->left);
        destroy(x->right);
        delete x;
    }

    // Returns subtree height, or -1 if any AVL/BST rule is broken.
    static int check(const Node* x, uint64_t lo, uint64_t hi, bool hasLo, bool hasHi, size_t& cnt) {
        if (!x) return 0;
        if ((hasLo && x->v.key <= lo) || (hasHi && x->v.key >= hi)) return -1;   // BST order
        int l = check(x->left, lo, x->v.key, hasLo, true, cnt);
        int r = check(x->right, x->v.key, hi, true, hasHi, cnt);
        if (l < 0 || r < 0 || abs(l - r) > 1) return -1;                    // balance
        if (x->height != 1 + max(l, r)) return -1;                          // stored height
        ++cnt;
        return 1 + max(l, r);
    }

public:
    AvlTree() = default;
    AvlTree(const AvlTree&) = delete;
    AvlTree& operator=(const AvlTree&) = delete;
    ~AvlTree() override { destroy(root_); }

    const char* name() const override { return "AVLTree"; }
    const char* auxName() const override { return "rotations"; }

    bool insert(const Variant& v) override {
        bool inserted = false;
        root_ = insertAt(root_, v, inserted);
        return inserted;
    }

    bool find(uint64_t key, Variant* out) const override {
        const Node* x = root_;
        while (x) {
            ++steps_;
            if (key == x->v.key) { if (out) *out = x->v; return true; }
            x = key < x->v.key ? x->left : x->right;
        }
        return false;
    }

    size_t rangeQuery(uint64_t lo, uint64_t hi, vector<Variant>* out) const override {
        size_t count = 0;
        if (lo <= hi) rangeAt(root_, lo, hi, out, count);
        return count;
    }

    bool erase(uint64_t key) override {
        bool erased = false;
        root_ = eraseAt(root_, key, erased);
        return erased;
    }

    size_t size() const override { return n_; }
    size_t memoryBytes() const override { return n_ * sizeof(Node); }
    void clear() override { destroy(root_); root_ = nullptr; n_ = 0; }

    // --- used by tests
    int height() const { return H(root_); }
    bool validate() const {            // true if BST order + AVL balance + stored heights + size are all correct
        size_t cnt = 0;
        return check(root_, 0, 0, false, false, cnt) >= 0 && cnt == n_;
    }
};
