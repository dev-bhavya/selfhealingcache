#pragma once
#include "Node.h"

class DoublyLinkedList {
private:
    Node* head;
    Node* tail;

public:
    DoublyLinkedList();
    void insertFront(Node* node);
    Node* getHead();
    Node* getTail();
    void removeNode(Node* node);
    void moveToFront(Node* node);
    Node* removeTail();
};