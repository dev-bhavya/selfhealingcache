#include "LRUCache.h"

using namespace std;

LRUCache:: LRUCache(size_t cap) : capacity(cap) {
    cout << "Initialise LRU Cache with capacity: " << cap << endl;
}