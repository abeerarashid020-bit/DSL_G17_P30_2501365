#ifndef MIN_HEAP_H
#define MIN_HEAP_H

#include "AppError.h"
#include "DynamicArray.h"

// Array-based binary min-heap. The element that compares smallest is always
// at index 0 (the root). For index i: parent = (i-1)/2, children = 2i+1, 2i+2.
// The order is given by a compare function: cmp(a,b) < 0 means a comes first.
// (Changing it into a max-heap only needs the comparison reversed.)
// insert / extractMin are O(log n), peek is O(1), buildFrom (heapify) is O(n).
template <typename T>
class MinHeap {
public:
    typedef int (*CompareFn)(const T&, const T&);

    explicit MinHeap(CompareFn compare) : cmp(compare) {}

    void insert(const T& value) {
        data.add(value);
        siftUp(data.size() - 1);
    }

    T& peek() {
        if (data.isEmpty()) throw AppError("Heap is empty");
        return data[0];
    }

    T extractMin() {
        if (data.isEmpty()) throw AppError("Heap is empty");
        T top = data[0];
        T last = data.removeLast();
        if (!data.isEmpty()) {
            data[0] = last;      // move the last element to the root
            siftDown(0);         // and push it down to its place
        }
        return top;
    }

    // Floyd's heapify: O(n). Used after loading all batches from file.
    void buildFrom(const DynamicArray<T>& values) {
        data = values;
        for (int i = data.size() / 2 - 1; i >= 0; i--) siftDown(i);
    }

    bool isEmpty() const { return data.isEmpty(); }
    int size() const { return data.size(); }
    void clear() { data.clear(); }

    // Read-only access to the underlying array (heap order, not sorted).
    const T& at(int index) const { return data[index]; }

    // Test helper: checks that every parent is <= its children.
    bool isValidHeap() const {
        for (int i = 1; i < data.size(); i++)
            if (cmp(data[i], data[(i - 1) / 2]) < 0) return false;
        return true;
    }

private:
    DynamicArray<T> data;
    CompareFn cmp;

    void siftUp(int i) {
        while (i > 0) {
            int parent = (i - 1) / 2;
            if (cmp(data[i], data[parent]) >= 0) break;
            data.swapItems(i, parent);
            i = parent;
        }
    }

    void siftDown(int i) {
        int n = data.size();
        while (true) {
            int left = 2 * i + 1;
            int right = left + 1;
            int smallest = i;
            if (left < n && cmp(data[left], data[smallest]) < 0) smallest = left;
            if (right < n && cmp(data[right], data[smallest]) < 0) smallest = right;
            if (smallest == i) break;
            data.swapItems(i, smallest);
            i = smallest;
        }
    }
};

#endif
