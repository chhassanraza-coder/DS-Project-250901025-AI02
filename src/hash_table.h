// hash_table.h - OPTIMISED structure for exact lookup: open-addressed hash table.
//   Collision rule: quadratic (triangular) probing. Probe i is  (h + i(i+1)/2) mod capacity.
//   With a power-of-two capacity this sequence visits EVERY slot, so an empty slot is
//   always found while the load factor stays below 1. We keep (live + deleted) <= capacity/2.
//   Delete uses a TOMBSTONE (slot marked DELETED) so probe chains are not broken.
//   find / insert / erase: O(1) average, O(n) worst case.   range query: O(capacity) full scan.
#pragma once
#include "data_structure.h"

using namespace std;

class HashTable : public DataStructure {
    enum State : uint8_t { EMPTY = 0, FULL = 1, DELETED = 2 };
    struct Slot {
        Variant v{};
        State state = EMPTY;
    };
    static constexpr size_t kInitialCapacity = 16;     // must stay a power of two
    static constexpr size_t kNpos = static_cast<size_t>(-1);

    Slot* slots_ = nullptr;
    size_t cap_ = 0;
    size_t live_ = 0;      // FULL slots
    size_t used_ = 0;      // FULL + DELETED slots (what limits probing)

    static uint64_t mix(uint64_t x) {                  // splitmix64 finalizer: spreads keys evenly
        x ^= x >> 30; x *= 0xbf58476d1ce4e5b9ULL;
        x ^= x >> 27; x *= 0x94d049bb133111ebULL;
        x ^= x >> 31;
        return x;
    }

    void allocate(size_t cap) { slots_ = new Slot[cap]; cap_ = cap; live_ = used_ = 0; }

    size_t locate(uint64_t key) const {                // index of key, or kNpos
        const size_t mask = cap_ - 1;
        size_t idx = mix(key) & mask;
        for (size_t i = 0; i < cap_; ++i) {
            ++steps_;                                  // one probe = one slot inspected
            const Slot& s = slots_[idx];
            if (s.state == EMPTY) return kNpos;        // chain ends: key absent
            if (s.state == FULL && s.v.key == key) return idx;
            idx = (idx + i + 1) & mask;                // triangular step: +1, +2, +3, ...
        }
        return kNpos;
    }

    // Rebuild into a new array. Drops all tombstones. Grows only if the live data needs it.
    void rehash() {
        size_t newCap = ((live_ + 1) * 4 > cap_) ? cap_ * 2 : cap_;
        Slot* old = slots_;
        size_t oldCap = cap_;
        allocate(newCap);
        const size_t mask = cap_ - 1;
        for (size_t j = 0; j < oldCap; ++j) {
            if (old[j].state != FULL) continue;
            size_t idx = mix(old[j].v.key) & mask;
            for (size_t i = 0; slots_[idx].state != EMPTY; ++i) { ++steps_; idx = (idx + i + 1) & mask; }
            ++steps_;
            slots_[idx].v = old[j].v;
            slots_[idx].state = FULL;
            ++live_; ++used_;
        }
        delete[] old;
        ++aux_;
    }

public:
    HashTable() { allocate(kInitialCapacity); }
    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;
    ~HashTable() override { delete[] slots_; }

    const char* name() const override { return "HashTable"; }
    const char* auxName() const override { return "rehashes"; }

    bool insert(const Variant& v) override {
        if ((used_ + 1) * 2 > cap_) rehash();          // keep load factor <= 0.5
        const size_t mask = cap_ - 1;
        size_t idx = mix(v.key) & mask;
        size_t firstDeleted = kNpos;
        for (size_t i = 0; i < cap_; ++i) {
            ++steps_;
            Slot& s = slots_[idx];
            if (s.state == EMPTY) {                    // key is not in the table: place it
                Slot& target = (firstDeleted != kNpos) ? slots_[firstDeleted] : s;
                if (firstDeleted == kNpos) ++used_;    // reusing a tombstone keeps used_ unchanged
                target.v = v;
                target.state = FULL;
                ++live_;
                return true;
            }
            if (s.state == FULL && s.v.key == v.key) return false;       // duplicate
            if (s.state == DELETED && firstDeleted == kNpos) firstDeleted = idx;
            idx = (idx + i + 1) & mask;
        }
        return false;   // unreachable while load factor <= 0.5
    }

    bool find(uint64_t key, Variant* out) const override {
        size_t idx = locate(key);
        if (idx == kNpos) return false;
        if (out) *out = slots_[idx].v;
        return true;
    }

    size_t rangeQuery(uint64_t lo, uint64_t hi, vector<Variant>* out) const override {
        size_t count = 0;                              // hashing destroys order: scan every slot
        for (size_t j = 0; j < cap_; ++j) {
            ++steps_;
            if (slots_[j].state == FULL && slots_[j].v.key >= lo && slots_[j].v.key <= hi) {
                ++count;
                if (out) out->push_back(slots_[j].v);
            }
        }
        return count;
    }

    bool erase(uint64_t key) override {
        size_t idx = locate(key);
        if (idx == kNpos) return false;
        slots_[idx].state = DELETED;                   // tombstone, NOT EMPTY
        --live_;
        return true;
    }

    size_t size() const override { return live_; }
    size_t memoryBytes() const override { return cap_ * sizeof(Slot); }
    void clear() override { delete[] slots_; allocate(kInitialCapacity); }

    // --- used by tests
    size_t capacity() const { return cap_; }
    double loadFactor() const { return static_cast<double>(used_) / static_cast<double>(cap_); }
};
