#pragma once

#include <chrono>

struct Node {
    int key;
    int value;
    Node* next;
    Node* prev;
    std::chrono::steady_clock::time_point expiresAt;

    Node(int key, int value, std::chrono::steady_clock::time_point expiryTime)
        : key(key), value(value), next(nullptr), prev(nullptr), expiresAt(expiryTime) {}

};