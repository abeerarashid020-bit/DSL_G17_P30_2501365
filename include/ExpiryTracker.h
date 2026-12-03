#ifndef EXPIRY_TRACKER_H
#define EXPIRY_TRACKER_H

#include "Batch.h"
#include "Date.h"
#include "DynamicArray.h"
#include "MinHeap.h"

// Min-heap of every batch that has an expiry date, ordered by expiry date
// (then received date, then batch id). The root is always the next batch to
// expire. Batches that are used up are NOT searched for and removed; they are
// thrown away when they reach the root ("lazy deletion").
class ExpiryTracker {
public:
    ExpiryTracker();

    void registerBatch(Batch* batch);                       // O(log m)
    Batch* peekNext();                                      // next ACTIVE batch to expire, or nullptr
    void extractExpired(const Date& today, DynamicArray<Batch*>& out);   // roots with expiry < today
    void upcoming(int count, DynamicArray<Batch*>& out) const;          // first N active, in order
    void expiringWithin(const Date& today, int days, DynamicArray<Batch*>& out) const;
    void rebuild(const DynamicArray<Batch*>& batches);      // heapify, O(m)
    void clear() { heap.clear(); }

    int heapSize() const { return heap.size(); }            // includes stale entries
    bool heapIsValid() const { return heap.isValidHeap(); }

    static int compareExpiry(Batch* const& a, Batch* const& b);

private:
    MinHeap<Batch*> heap;
};

#endif
