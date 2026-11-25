#ifndef LINKED_STACK_H
#define LINKED_STACK_H

#include "AppError.h"
#include "DynamicArray.h"
#include "ListNode.h"

// LIFO stack made of linked nodes with a top pointer.
// Used for the batches of STACKED_BIN products: the newest batch is put on
// top and is the first one issued. push, pop and peek are O(1).
template <typename T>
class LinkedStack {
public:
    LinkedStack() : top(nullptr), count(0) {}
    ~LinkedStack() { clear(); }

    LinkedStack(const LinkedStack&) = delete;
    LinkedStack& operator=(const LinkedStack&) = delete;

    void push(const T& value) {
        ListNode<T>* node = new ListNode<T>(value);
        node->next = top;
        top = node;
        count++;
    }

    T pop() {
        if (top == nullptr) throw AppError("Stack is empty");
        ListNode<T>* old = top;
        T value = old->data;
        top = top->next;
        delete old;
        count--;
        return value;
    }

    T& peek() {
        if (top == nullptr) throw AppError("Stack is empty");
        return top->data;
    }

    bool isEmpty() const { return top == nullptr; }
    int size() const { return count; }

    void clear() {
        while (top != nullptr) {
            ListNode<T>* next = top->next;
            delete top;
            top = next;
        }
        count = 0;
    }

    // Copies the elements from top to bottom.
    void toArray(DynamicArray<T>& out) const {
        for (ListNode<T>* cur = top; cur != nullptr; cur = cur->next) out.add(cur->data);
    }

private:
    ListNode<T>* top;
    int count;
};

#endif
