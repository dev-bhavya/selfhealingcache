
#include <iostream>
#include <vector>
#include <unordered_map>

using namespace std;

#include "Node.h"
#include "DoublyLinkedList.h"
#include "LRUCache.h"

vector<int> printForward(const Node* node) {
    vector<int> ans;
    while (node != nullptr) {
        ans.push_back(node->key);
        node = node->next;
    }
    return ans;
}

vector<int> printBackward(const Node* node) {
    vector<int> ans;
    while (node != nullptr) {
        ans.push_back(node->key);
        node = node->prev;
    }
    return ans;
}

int getValue(unordered_map<int,Node*>&mapping, DoublyLinkedList&list, int key) {
    auto itr = mapping.find(key);
    if(itr!=mapping.end()) {
        list.moveToFront(itr->second);
        return itr->second->value;
    }
    return -1;
}

bool updateExistingValue(unordered_map<int, Node*>&mapping, DoublyLinkedList&list, int key, int newValue) {
    auto itr = mapping.find(key);
    if(itr!=mapping.end()) {
        list.moveToFront(itr->second);
        itr->second->value=newValue;
        return true;
    }
    return false;
}

bool insertNewNode(unordered_map<int, Node*>&mapping, DoublyLinkedList&list, Node* node) {
    if(node==nullptr) return false;
    auto itr = mapping.find(node->key);
    if(itr!=mapping.end()) {
        return false;
    } else {
        mapping.insert({node->key, node});
        list.insertFront(node);
        return true;
    }
}

Node* evictIfNeeded(unordered_map<int, Node*>&mapping, DoublyLinkedList&list, size_t capacity) {
    if(mapping.size() <= capacity) return nullptr;
    else {
        Node* tail = list.removeTail();
        mapping.erase(tail->key);
        return tail;
    }
}


int main() {
    
    LRUCache cache(2);
    cout << cache.size() << endl;
    cout << cache.contains(1) << endl;

    cout << cache.putNew(1,10) << endl;
    cout << cache.putNew(2,20) << endl;
    cout << cache.size() << endl;

    cout << cache.putNew(3,30) << endl;
    cout << cache.size() << endl;
    cout << cache.contains(1) << endl;
    cout << cache.contains(2) << endl;
    cout << cache.contains(3) << endl;
    cout << cache.putNew(3,300) << endl;

    cout << cache.size() << endl;
    
    


    return 0;
}