// factory.h - one place that knows every structure. When you finish the AVL tree and
// the hash table, add them here and the CLI, tests and benchmarks pick them up.
#pragma once
#include <memory>
#include <string>
#include <vector>
#include "data_structure.h"
#include "doubly_linked_list.h"
#include "avl_tree.h"
#include "hash_table.h"

using namespace std;

inline vector<string> structureNames() {
    return {"list", "avl", "hash"};
}

inline unique_ptr<DataStructure> makeStructure(const string& name) {
    if (name == "list") return make_unique<DoublyLinkedList>();
    if (name == "avl")  return make_unique<AvlTree>();
    if (name == "hash") return make_unique<HashTable>();
    return nullptr;
}
