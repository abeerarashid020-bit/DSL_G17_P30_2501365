#ifndef LINKED_QUEUE_H
#define LINKED_QUEUE_H

#include "AppError.h"
#include "DynamicArray.h"
#include "ListNode.h"

// FIFO queue made of linked nodes with head (front) and tail (back) pointers.
// Used for the batches of PERISHABLE / GENERAL products (oldest batch leaves
// first) and for the pending alert list (oldest alert shown first).
// enqueue, dequeue and peek are all O(1).
template <typename T>
class LinkedQueue {
public:
    LinkedQueue() : head(nullptr), tail(nullptr), count(0) {}
    ~LinkedQueue() { clear(); }

    // A queue owns its nodes, so copying is disabled to avoid double deletes.
    LinkedQueue(const LinkedQueue&) = delete;
    LinkedQueue& operator=(const LinkedQueue&) = delete;

    void enqueue(const T& value) {
        ListNode<T>* node = new ListNode<T>(value);
        if (tail == nullptr) {          // empty queue
            head = tail = node;
        } else {
            tail->next = node;
            tail = node;
        }
        count++;
    }

    T dequeue() {
        if (head == nullptr) throw AppError("Queue is empty");
        ListNode<T>* old = head;
        T value = old->data;
        head = head->next;
        if (head == nullptr) tail = nullptr;   // queue became empty
        delete old;
        count--;
        return value;
    }

    T& peek() {
        if (head == nullptr) throw AppError("Queue is empty");
        return head->data;
    }

    bool isEmpty() const { return head == nullptr; }
    int size() const { return count; }

    void clear() {
        while (head != nullptr) {
            ListNode<T>* next = head->next;
            delete head;
            head = next;
        }
        tail = nullptr;
        count = 0;
    }

    // Copies the elements from front to back (used for display and saving).
    void toArray(DynamicArray<T>& out) const {
        for (ListNode<T>* cur = head; cur != nullptr; cur = cur->next) out.add(cur->data);
    }

private:
    ListNode<T>* head;
    ListNode<T>* tail;
    int count;
};

#endif
