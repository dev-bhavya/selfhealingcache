#pragma once

#include "Node.h"
#include "DoublyLinkedList.h"
#include <unordered_map>

/* 
    LRUCache owns every dynamically created Node.
    mapping contains non-owning pointers.
    list contains non-owning pointers.
    LRUCache must delete nodes during eviction or destruction.
*/

class LRUCache {
private:
    size_t capacity;
    std::unordered_map<int, Node*> mapping;
    DoublyLinkedList list;

public:
    LRUCache(size_t cap);
    LRUCache(const LRUCache&) = delete; // preventing cache copy
    LRUCache& operator=(const LRUCache&) = delete; // preventing cache copy and assignment
    bool putNew(int key, int value);
    size_t const size();
    bool const contains(int key);
    ~LRUCache();
};