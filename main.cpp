

#include <iostream>
#include <vector>
#include <unordered_map>

using namespace std;

struct Node {
    int key;
    int value;
    Node* next;
    Node* prev;

    Node(int key, int value)
        : key(key), value(value), next(nullptr), prev(nullptr) {}
};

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

class DoublyLinkedList {
// Important Comments for Design
// head = most recently used
// tail = least recently used
// next moves from head toward tail
// prev moves from tail toward head
private:
    Node* head;
    Node* tail;

public:
    DoublyLinkedList() : head(nullptr), tail(nullptr) {
        cout << "initiallised a doubly linked list" <<endl;
    } 

    void insertFront(Node* node) {
        if(head==nullptr && tail==nullptr) {
            node->next = nullptr;
            node->prev = nullptr;
            head = node;
            tail = node;
            return;

        } else {
            node->next = head;
            node->prev = nullptr;
            head->prev = node;
            head = node;
        }
    }

    Node* headOfList() {
        return head;
    }

    Node* tailOfList() {
        return tail;
    }

    void removeNode(Node* node) {
        if(node==nullptr)return;
        if(head==node && tail==node) {
            head=nullptr; tail=nullptr;
        }
        else if(node==head) {
            head = head->next;
            head->prev = nullptr;
        }
        else if(node==tail) {
            tail = tail->prev;
            tail->next = nullptr;
        }
        else {
            Node* nodeA = node->prev;
            Node* nodeC = node->next;
            nodeA->next = nodeC;
            nodeC->prev = nodeA;
        }

        node->next = nullptr;
        node->prev = nullptr;
        return;

    }

    void moveToFront(Node* node) {
        if(node==nullptr || node==head) return;
        removeNode(node);
        insertFront(node);
    }

    Node* removeTail() {
        if(tail==nullptr && head==nullptr) return nullptr;
        Node* node = tail;
        removeNode(node);
        node->next=nullptr; node->prev=nullptr;
        return node;
    }

};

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
    Node node1(1, 10);
    Node node2(2, 20);
    Node node3(3, 30);
    
    DoublyLinkedList list1;
    list1.insertFront(&node1);
    list1.insertFront(&node2);
    list1.insertFront(&node3);


    vector<int> forwardTraversal = printForward(list1.headOfList());
    for (int key : forwardTraversal) {
        cout << key << " ";
    }
    cout << "\n";

    vector<int> backwardTraversal = printBackward(list1.tailOfList());
    for (int key : backwardTraversal) {
        cout << key << " ";
    }
    cout << "\n";


    unordered_map<int, Node*> mapping;
    mapping.insert({1,&node1});
    mapping.insert({2,&node2});
    mapping.insert({3,&node3});


    Node node4(4,40);
    cout << insertNewNode(mapping, list1, &node4) << endl;
    cout << mapping.size() << endl;
    forwardTraversal = printForward(list1.headOfList());
    for (int key : forwardTraversal) {
        cout << key << " ";
    }
    cout << "\n";
    backwardTraversal = printBackward(list1.tailOfList());
    for (int key : backwardTraversal) {
        cout << key << " ";
    }
    cout << "\n";    

    Node* removedNode = evictIfNeeded(mapping, list1, 3);
    if(removedNode==&node1) cout << "matched with node1" << endl;
    cout << removedNode->key << endl;
    cout << mapping.size() << endl;
    cout << getValue(mapping, list1, removedNode->key) << endl;
    forwardTraversal = printForward(list1.headOfList());
    for (int key : forwardTraversal) {
        cout << key << " ";
    }
    cout << "\n";
    backwardTraversal = printBackward(list1.tailOfList());
    for (int key : backwardTraversal) {
        cout << key << " ";
    }
    cout << "\n";  
    
    


    removedNode = evictIfNeeded(mapping, list1, 3);
    if(removedNode==nullptr) cout << "removed node was a null ptr" << endl;
    cout << mapping.size() << endl;
    forwardTraversal = printForward(list1.headOfList());
    for (int key : forwardTraversal) {
        cout << key << " ";
    }
    cout << "\n";
    backwardTraversal = printBackward(list1.tailOfList());
    for (int key : backwardTraversal) {
        cout << key << " ";
    }
    cout << "\n";     

    return 0;
}

