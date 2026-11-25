#ifndef LIST_NODE_H
#define LIST_NODE_H

// Singly linked node shared by LinkedQueue and LinkedStack.
template <typename T>
class ListNode {
public:
    T data;
    ListNode<T>* next;

    explicit ListNode(const T& value) : data(value), next(nullptr) {}
};

#endif
