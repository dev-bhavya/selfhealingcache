#pragma once

#include "Node.h"
#include "DoublyLinkedList.h"
#include <unordered_map>
#include <optional>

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
    size_t size() const;
    bool  contains(int key) const;
    ~LRUCache();
    std::optional<int> get(int key);
    void put(int key, int value, std::chrono::milliseconds ttl);
};