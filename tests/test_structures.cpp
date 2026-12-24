// test_structures.cpp - runs the SAME randomized conformance test on every structure in
// factory.h and checks every answer against map (allowed here as a test oracle only).
#include <algorithm>
#include <cassert>
#include <iostream>
#include <map>
#include <random>
#include "../src/factory.h"

using namespace std;

static Variant mk(uint64_t key, uint32_t id) { return Variant{key, id, 1, 1, 'A', 'C', 1.0f}; }

static bool sameKeys(vector<Variant> got, const map<uint64_t, Variant>& ref, uint64_t lo, uint64_t hi) {
    vector<uint64_t> a, b;
    for (auto& v : got) a.push_back(v.key);
    for (auto it = ref.lower_bound(lo); it != ref.end() && it->first <= hi; ++it) b.push_back(it->first);
    sort(a.begin(), a.end());
    return a == b;
}

static int testOne(const string& name) {
    int failures = 0;
    auto check = [&](bool ok, const char* what) { if (!ok) { cout << "  FAIL [" << name << "]: " << what << "\n"; ++failures; } };

    auto ds = makeStructure(name);

    // --- edge cases on an empty structure
    check(ds->size() == 0, "starts empty");
    check(!ds->find(makeKey(1, 5), nullptr), "find on empty");
    check(!ds->erase(makeKey(1, 5)), "erase on empty");
    check(ds->rangeQuery(0, ~0ull, nullptr) == 0, "range on empty");

    // --- basic behaviour + duplicates
    check(ds->insert(mk(makeKey(7, 100), 1)), "insert new");
    check(!ds->insert(mk(makeKey(7, 100), 2)), "duplicate insert rejected");
    check(ds->size() == 1, "size after duplicate");
    Variant out{};
    check(ds->find(makeKey(7, 100), &out) && out.markerId == 1, "find returns stored record");
    check(ds->erase(makeKey(7, 100)) && ds->size() == 0, "erase only element");
    ds->clear();

    // --- randomized workload vs map oracle
    mt19937_64 rng(12345);
    map<uint64_t, Variant> ref;
    for (int step = 0; step < 20000; ++step) {
        uint64_t key = makeKey(1 + rng() % 3, 1 + rng() % 400);   // small space -> many collisions/duplicates
        switch (rng() % 4) {
            case 0: { bool a = ds->insert(mk(key, step)); bool b = ref.emplace(key, mk(key, step)).second; check(a == b, "insert result matches"); break; }
            case 1: { bool a = ds->erase(key); bool b = ref.erase(key) > 0; check(a == b, "erase result matches"); break; }
            case 2: { Variant v{}; bool a = ds->find(key, &v); auto it = ref.find(key); check(a == (it != ref.end()), "find result matches"); if (a && it != ref.end()) check(v.markerId == it->second.markerId, "find returns right record"); break; }
            default: {
                uint64_t lo = makeKey(1 + rng() % 3, 1 + rng() % 400), hi = lo + rng() % 150;
                vector<Variant> got; size_t n = ds->rangeQuery(lo, hi, &got);
                check(n == got.size() && sameKeys(got, ref, lo, hi), "range query matches");
            }
        }
        if (failures > 5) break;
        check(ds->size() == ref.size(), "size matches");
        if (auto* avl = dynamic_cast<AvlTree*>(ds.get())) check(avl->validate(), "AVL invariants hold after every operation");
        if (auto* ht = dynamic_cast<HashTable*>(ds.get())) check(ht->loadFactor() <= 0.5 + 1e-9, "hash load factor <= 0.5");
    }
    // --- bulk load path
    ds->clear();
    vector<Variant> bulk;
    for (uint32_t i = 0; i < 1000; ++i) bulk.push_back(mk(makeKey(2, i * 3 + 1), i));
    ds->load(bulk);
    check(ds->size() == 1000, "bulk load size");
    for (uint32_t i = 0; i < 1000; i += 97) check(ds->find(makeKey(2, i * 3 + 1), nullptr), "bulk loaded record findable");

    // --- churn: fill, delete everything, refill with different keys (tombstones / rebalancing)
    ds->clear();
    for (uint32_t i = 0; i < 2000; ++i) ds->insert(mk(makeKey(3, i + 1), i));
    for (uint32_t i = 0; i < 2000; ++i) check(ds->erase(makeKey(3, i + 1)), "churn erase");
    check(ds->size() == 0, "empty after deleting everything");
    for (uint32_t i = 0; i < 2000; ++i) ds->insert(mk(makeKey(4, i + 1), i));
    check(ds->size() == 2000, "size after refill");
    check(!ds->find(makeKey(3, 5), nullptr) && ds->find(makeKey(4, 5), nullptr), "old keys gone, new keys present");
    if (auto* avl = dynamic_cast<AvlTree*>(ds.get())) check(avl->validate(), "AVL valid after churn");

    // --- AVL only: ascending inserts are the worst case for a plain BST; AVL height must stay ~log2(n)
    if (auto* avl = dynamic_cast<AvlTree*>(ds.get())) {
        avl->clear();
        for (uint32_t i = 1; i <= 100000; ++i) avl->insert(mk(makeKey(1, i), i));
        check(avl->validate(), "AVL valid after 100k ascending inserts");
        check(avl->height() <= 24, "AVL height <= 1.44*log2(n) (24 for 100k)");   // a plain BST would be 100000
        for (uint32_t i = 1; i <= 100000; i += 2) avl->erase(makeKey(1, i));
        check(avl->validate() && avl->size() == 50000, "AVL valid after deleting every other key");
    }
    return failures;
}

int main() {
    int total = 0;
    for (const auto& name : structureNames()) {
        int f = testOne(name);
        cout << (f == 0 ? "PASS  " : "FAIL  ") << name << "\n";
        total += f;
    }
    return total == 0 ? 0 : 1;
}
