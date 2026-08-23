#include <iostream>
#include "DoublyLinkedList.h"
using namespace std;

// Important Comments for Design
// head = most recently used
// tail = least recently used
// next moves from head toward tail
// prev moves from tail toward head

    DoublyLinkedList :: DoublyLinkedList() : head(nullptr), tail(nullptr) {
        cout << "initiallised a doubly linked list" <<endl;
    } 

    void DoublyLinkedList::insertFront(Node* node) {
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

    Node* DoublyLinkedList::getHead() {
        return head;
    }

    Node* DoublyLinkedList::getTail() {
        return tail;
    }

    void DoublyLinkedList::removeNode(Node* node) {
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

    void DoublyLinkedList::moveToFront(Node* node) {
        if(node==nullptr || node==head) return;
        removeNode(node);
        insertFront(node);
    }

    Node* DoublyLinkedList::removeTail() {
        if(tail==nullptr && head==nullptr) return nullptr;
        Node* node = tail;
        removeNode(node);
        node->next=nullptr; node->prev=nullptr;
        return node;
    }
