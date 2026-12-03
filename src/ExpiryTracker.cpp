#include "../include/ExpiryTracker.h"
#include "../include/MergeSort.h"

ExpiryTracker::ExpiryTracker() : heap(compareExpiry) {}

int ExpiryTracker::compareExpiry(Batch* const& a, Batch* const& b) {
    long ea = a->expiryDate.toDayNumber(), eb = b->expiryDate.toDayNumber();
    if (ea != eb) return ea < eb ? -1 : 1;
    long ra = a->receivedDate.toDayNumber(), rb = b->receivedDate.toDayNumber();
    if (ra != rb) return ra < rb ? -1 : 1;
    if (a->batchId == b->batchId) return 0;
    return a->batchId < b->batchId ? -1 : 1;
}

void ExpiryTracker::registerBatch(Batch* batch) {
    if (batch->hasExpiry()) heap.insert(batch);
}

Batch* ExpiryTracker::peekNext() {
    while (!heap.isEmpty() && !heap.peek()->isActive()) heap.extractMin();   // lazy cleanup
    return heap.isEmpty() ? nullptr : heap.peek();
}

void ExpiryTracker::extractExpired(const Date& today, DynamicArray<Batch*>& out) {
    // Every expired batch is at or near the root, so we stop at the first
    // root that is still valid: O(k log m) for k expired batches.
    while (!heap.isEmpty() && heap.peek()->isExpiredOn(today)) {
        Batch* b = heap.extractMin();
        if (b->isActive()) out.add(b);   // used-up / discarded ones are just dropped
    }
}

void ExpiryTracker::upcoming(int count, DynamicArray<Batch*>& out) const {
    // Work on a copy so the real heap is not changed: O(k log m).
    MinHeap<Batch*> copy = heap;
    while (!copy.isEmpty() && out.size() < count) {
        Batch* b = copy.extractMin();
        if (b->isActive()) out.add(b);
    }
}

void ExpiryTracker::expiringWithin(const Date& today, int days, DynamicArray<Batch*>& out) const {
    Date limit = today.addDays(days);
    for (int i = 0; i < heap.size(); i++) {
        Batch* b = heap.at(i);
        if (b->isActive() && b->expiryDate <= limit) out.add(b);
    }
    MergeSort<Batch*>::sort(out, compareExpiry);
}

void ExpiryTracker::rebuild(const DynamicArray<Batch*>& batches) {
    DynamicArray<Batch*> withExpiry;
    for (int i = 0; i < batches.size(); i++)
        if (batches[i]->hasExpiry() && batches[i]->isActive()) withExpiry.add(batches[i]);
    heap.buildFrom(withExpiry);
}
