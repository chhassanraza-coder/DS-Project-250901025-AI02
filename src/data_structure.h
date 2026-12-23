// data_structure.h - the common interface all structures implement, so the
// benchmark harness can run the exact same workload on each of them.
#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>
#include "variant.h"

using namespace std;

class DataStructure {
public:
    virtual ~DataStructure() = default;

    virtual const char* name() const = 0;

    // Insert a variant. Returns false (and stores nothing) if the key already exists.
    virtual bool insert(const Variant& v) = 0;
    // Exact lookup by key. Copies the record to *out (if out != nullptr).
    virtual bool find(uint64_t key, Variant* out) const = 0;
    // All records with lo <= key <= hi. Returns how many matched; fills *out if given.
    // Result order is NOT guaranteed (sort it yourself if you need order).
    virtual size_t rangeQuery(uint64_t lo, uint64_t hi, vector<Variant>* out) const = 0;
    // Delete by key. Returns false if the key was not present.
    virtual bool erase(uint64_t key) = 0;

    virtual size_t size() const = 0;
    // Estimated bytes used by the structure's own nodes/slots (not the OS-level RSS).
    virtual size_t memoryBytes() const = 0;
    virtual void clear() = 0;

    // Bulk load of a dataset known to contain unique keys. Default = repeated insert.
    // A structure may override this with a faster path (e.g. the list skips the
    // O(n) duplicate check, otherwise loading 100k records would take O(n^2)).
    virtual void load(const vector<Variant>& records) {
        for (const auto& r : records) insert(r);
    }

    // Structure-specific work counter: nodes visited (list), probes (hash),
    // comparisons + rotations (AVL). Used in the report next to wall-clock time.
    uint64_t steps() const { return steps_; }
    void resetSteps() { steps_ = 0; }

    // A second, structure-specific counter reported by the benchmark:
    // AVL = rotations performed, hash table = rehashes performed, list = none.
    virtual const char* auxName() const { return "none"; }
    uint64_t aux() const { return aux_; }

protected:
    mutable uint64_t steps_ = 0;
    uint64_t aux_ = 0;
};
