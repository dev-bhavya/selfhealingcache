#pragma once

struct Node {
    int key;
    int value;
    Node* next;
    Node* prev;

    Node(int key, int value)
        : key(key), value(value), next(nullptr), prev(nullptr) {}

};