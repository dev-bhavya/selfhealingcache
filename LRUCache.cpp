#include "LRUCache.h"
#include <iostream>
using namespace std;

// Constructor
LRUCache:: LRUCache(size_t cap) : capacity(cap) {
    cout << "Initialise LRU Cache with capacity: " << cap << endl;
}

// Destructor
LRUCache :: ~LRUCache() {
    while(list.getTail()!=nullptr) {
        Node* temp = list.removeTail();
        mapping.erase(temp->key);
        delete temp;
    }

    cout << "Cache is deleted" << endl;
}

bool LRUCache::putNew(int key, int value) {
    if(contains(key)) return false;
    Node* node = new Node(key, value);
    mapping.insert({key, node});
    list.insertFront(node);
    if(size()>capacity) {
        Node* temp = list.removeTail();
        mapping.erase(temp->key);
        delete temp;
    }
    return true;
}

size_t const LRUCache::size() {
    return mapping.size();
}

bool const LRUCache::contains(int key) {
    auto itr = mapping.find(key);
    if(itr == mapping.end()) return false;
    return true;
}