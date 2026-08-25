#include "LRUCache.h"
#include <iostream>
#include <optional>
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

size_t LRUCache::size() const{
    return mapping.size();
}

bool LRUCache::contains(int key) const {
    auto itr = mapping.find(key);
    if(itr == mapping.end()) return false;
    return true;
}

std::optional<int> LRUCache :: get(int key) {
    auto itr     = mapping.find(key);
    if(itr == mapping.end()) return nullopt;
    
    Node* temp = itr->second;
    list.moveToFront(temp);
    return temp->value;
}

void LRUCache :: put(int key, int value, std::chrono::milliseconds ttl) {

    // creating a New Time Point
    std::chrono::steady_clock::time_point expiry_time = std::chrono::steady_clock::now() + ttl;

    if(capacity==0) return;

    // If the Key already exists in the Cache
    if(contains(key)) {
        Node* temp = mapping[key];
        temp->value=value;
        temp->expiresAt = expiry_time;
        list.moveToFront(temp);        
    }

    // If the Key is newly created
    else {
        Node* node = new Node(key, value, expiry_time);
        mapping.insert({key, node});
        list.insertFront(node);
    }

    // If the Cache is crossing its capacity
    if(size()>capacity) {
        Node* temp = list.removeTail();
        mapping.erase(temp->key);
        delete temp;
    }


}