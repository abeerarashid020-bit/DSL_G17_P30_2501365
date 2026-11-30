#ifndef MERGE_SORT_H
#define MERGE_SORT_H

#include "DynamicArray.h"

// Our own merge sort (library sorting functions are not allowed).
// Always O(n log n) time, O(n) extra space, and STABLE: equal elements keep
// their original order, so sorting a SKU-ordered list by quantity keeps SKU
// order among products with the same quantity.
// cmp(a,b) < 0 means a must come before b.
template <typename T>
class MergeSort {
public:
    typedef int (*CompareFn)(const T&, const T&);

    static void sort(DynamicArray<T>& arr, CompareFn cmp) {
        int n = arr.size();
        if (n < 2) return;
        T* temp = new T[n];
        sortRange(arr, temp, 0, n - 1, cmp);
        delete[] temp;
    }

private:
    static void sortRange(DynamicArray<T>& arr, T* temp, int low, int high, CompareFn cmp) {
        if (low >= high) return;
        int mid = low + (high - low) / 2;
        sortRange(arr, temp, low, mid, cmp);
        sortRange(arr, temp, mid + 1, high, cmp);
        merge(arr, temp, low, mid, high, cmp);
    }

    static void merge(DynamicArray<T>& arr, T* temp, int low, int mid, int high, CompareFn cmp) {
        int i = low, j = mid + 1, k = low;
        while (i <= mid && j <= high) {
            // "<= 0" takes from the left half on ties -> stable
            if (cmp(arr[i], arr[j]) <= 0) temp[k++] = arr[i++];
            else temp[k++] = arr[j++];
        }
        while (i <= mid) temp[k++] = arr[i++];
        while (j <= high) temp[k++] = arr[j++];
        for (int x = low; x <= high; x++) arr[x] = temp[x];
    }
};

#endif
