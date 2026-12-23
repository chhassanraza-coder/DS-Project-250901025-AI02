// doubly_linked_list.h - BASELINE structure: unsorted doubly linked list.
//   insert (with duplicate check) O(n)   insert at head O(1)
//   find O(n)   range query O(n) (must scan everything)   erase O(n) to find, O(1) to unlink
#pragma once
#include "data_structure.h"

using namespace std;

class DoublyLinkedList : public DataStructure {
    struct Node {
        Variant v;
        Node* prev;
        Node* next;
    };
    Node* head_ = nullptr;
    Node* tail_ = nullptr;
    size_t n_ = 0;

    Node* findNode(uint64_t key) const {
        for (Node* p = head_; p; p = p->next) {
            ++steps_;
            if (p->v.key == key) return p;
        }
        return nullptr;
    }
    void pushFront(const Variant& v) {
        Node* nd = new Node{v, nullptr, head_};
        if (head_) head_->prev = nd; else tail_ = nd;
        head_ = nd;
        ++n_;
    }

public:
    DoublyLinkedList() = default;
    DoublyLinkedList(const DoublyLinkedList&) = delete;            // owns raw pointers
    DoublyLinkedList& operator=(const DoublyLinkedList&) = delete;
    ~DoublyLinkedList() override { clear(); }

    const char* name() const override { return "DoublyLinkedList"; }

    bool insert(const Variant& v) override {
        if (findNode(v.key)) return false;   // keys must be unique -> O(n) scan
        pushFront(v);
        return true;
    }

    bool find(uint64_t key, Variant* out) const override {
        Node* p = findNode(key);
        if (!p) return false;
        if (out) *out = p->v;
        return true;
    }

    size_t rangeQuery(uint64_t lo, uint64_t hi, vector<Variant>* out) const override {
        size_t count = 0;
        for (Node* p = head_; p; p = p->next) {
            ++steps_;
            if (p->v.key >= lo && p->v.key <= hi) {
                ++count;
                if (out) out->push_back(p->v);
            }
        }
        return count;
    }

    bool erase(uint64_t key) override {
        Node* p = findNode(key);
        if (!p) return false;
        if (p->prev) p->prev->next = p->next; else head_ = p->next;
        if (p->next) p->next->prev = p->prev; else tail_ = p->prev;
        delete p;
        --n_;
        return true;
    }

    size_t size() const override { return n_; }
    size_t memoryBytes() const override { return n_ * sizeof(Node); }

    void clear() override {
        while (head_) {
            Node* nx = head_->next;
            delete head_;
            head_ = nx;
        }
        tail_ = nullptr;
        n_ = 0;
    }

    // Fast bulk load: input keys are unique, so skip the duplicate scan.
    void load(const vector<Variant>& records) override {
        for (const auto& r : records) pushFront(r);
    }
};
