#ifndef DYNAMIC_ARRAY_H
#define DYNAMIC_ARRAY_H

#include "AppError.h"

// Resizable array written from scratch (no library containers are used).
// add() is amortised O(1): when the array is full its capacity doubles.
template <typename T>
class DynamicArray {
public:
    explicit DynamicArray(int initialCapacity = 8)
        : items(nullptr), count(0), capacity(initialCapacity < 1 ? 1 : initialCapacity) {
        items = new T[capacity];
    }

    ~DynamicArray() { delete[] items; }

    // Deep copy (needed when a heap or a report list is copied).
    DynamicArray(const DynamicArray& other)
        : items(nullptr), count(other.count), capacity(other.capacity) {
        items = new T[capacity];
        for (int i = 0; i < count; i++) items[i] = other.items[i];
    }

    DynamicArray& operator=(const DynamicArray& other) {
        if (this == &other) return *this;
        T* fresh = new T[other.capacity];
        for (int i = 0; i < other.count; i++) fresh[i] = other.items[i];
        delete[] items;
        items = fresh;
        count = other.count;
        capacity = other.capacity;
        return *this;
    }

    void add(const T& value) {
        if (count == capacity) grow();
        items[count++] = value;
    }

    T& operator[](int index) {
        checkIndex(index);
        return items[index];
    }

    const T& operator[](int index) const {
        checkIndex(index);
        return items[index];
    }

    // Removes the element at index and shifts the rest left: O(n).
    void removeAt(int index) {
        checkIndex(index);
        for (int i = index; i < count - 1; i++) items[i] = items[i + 1];
        count--;
    }

    // Removes and returns the last element: O(1).
    T removeLast() {
        if (count == 0) throw AppError("DynamicArray: removeLast on empty array");
        count--;
        return items[count];
    }

    void swapItems(int a, int b) {
        checkIndex(a);
        checkIndex(b);
        T temp = items[a];
        items[a] = items[b];
        items[b] = temp;
    }

    void clear() { count = 0; }
    int size() const { return count; }
    bool isEmpty() const { return count == 0; }
    int getCapacity() const { return capacity; }

private:
    T* items;
    int count;
    int capacity;

    void grow() {
        int newCapacity = capacity * 2;
        T* bigger = new T[newCapacity];
        for (int i = 0; i < count; i++) bigger[i] = items[i];
        delete[] items;
        items = bigger;
        capacity = newCapacity;
    }

    void checkIndex(int index) const {
        if (index < 0 || index >= count) throw AppError("DynamicArray: index out of range");
    }
};

#endif
