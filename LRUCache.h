#include "Node.h"
#include "DoublyLinkedList.h"
#include <unordered_map>
#include <iostream>
using namespace std;

/* 
    LRUCache owns every dynamically created Node.
    mapping contains non-owning pointers.
    list contains non-owning pointers.
    LRUCache must delete nodes during eviction or destruction.
*/

class LRUCache {
private:
    int capacity;
    unordered_map<int, Node*> mapping;
    DoublyLinkedList list;

public:
    LRUCache(int cap);
};