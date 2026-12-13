// factory.h - one place that knows every structure. When you finish the AVL tree and
// the hash table, add them here and the CLI, tests and benchmarks pick them up.
#pragma once
#include <memory>
#include <string>
#include <vector>
#include "data_structure.h"
#include "doubly_linked_list.h"
// #include "avl_tree.h"          // <- step 2
// #include "hash_table.h"        // <- step 3

inline std::vector<std::string> structureNames() {
    return {"list" /*, "avl", "hash"*/};
}

inline std::unique_ptr<DataStructure> makeStructure(const std::string& name) {
    if (name == "list") return std::make_unique<DoublyLinkedList>();
    // if (name == "avl")  return std::make_unique<AvlTree>();
    // if (name == "hash") return std::make_unique<HashTable>();
    return nullptr;
}
