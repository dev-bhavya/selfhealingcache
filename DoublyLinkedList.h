#pragma once
#include "Node.h"

class DoublyLinkedList {
private:
    Node* head;
    Node* tail;

public:
    DoublyLinkedList();
    DoublyLinkedList(const DoublyLinkedList&) = delete;
    DoublyLinkedList& operator=(const DoublyLinkedList&) = delete;
    void insertFront(Node* node);
    Node* getHead();
    Node* getTail();
    void removeNode(Node* node);
    void moveToFront(Node* node);
    Node* removeTail();
};