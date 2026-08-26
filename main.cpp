
#include <iostream>
#include <vector>
#include <unordered_map>
#include <thread>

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
    cache.put(1,10,chrono::seconds(5));

    cout << cache.contains(1) << endl;
    
    cache.put(1,100,chrono::milliseconds(100));
    this_thread::sleep_for(chrono::milliseconds(150));
    optional<int> result = cache.get(1);

    if(result.has_value()==false) cout << "optional doesn't have anything" << endl;
    else {
        cout << result.value() << endl;
    }

    return 0;
}