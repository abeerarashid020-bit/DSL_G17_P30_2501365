#include "../include/Product.h"

Product::Product(const std::string& sku, const std::string& name, const std::string& barcode,
                 const std::string& category, ProductType type, const std::string& unit,
                 double unitPrice, int reorderLevel)
    : sku(sku), name(name), barcode(barcode), category(category), type(type), unit(unit),
      unitPrice(unitPrice), reorderLevel(reorderLevel), availableQty(0), alertLevel(0) {}

void Product::addBatch(Batch* batch) {
    if (usesLifo()) lifoStack.push(batch);      // newest batch on top
    else fifoQueue.enqueue(batch);              // oldest batch stays at the front
    if (batch->isActive()) availableQty += batch->remainingQty;
}

// Returns the batch at the issuing end (queue front or stack top).
// A batch there that is no longer ACTIVE (for example EXPIRED by the sweep
// while it was still inside the container) is thrown away first. This is
// "lazy deletion": we never search the middle of the queue/stack.
Batch* Product::peekNextBatch() {
    if (usesLifo()) {
        while (!lifoStack.isEmpty() && !lifoStack.peek()->isActive()) lifoStack.pop();
        return lifoStack.isEmpty() ? nullptr : lifoStack.peek();
    }
    while (!fifoQueue.isEmpty() && !fifoQueue.peek()->isActive()) fifoQueue.dequeue();
    return fifoQueue.isEmpty() ? nullptr : fifoQueue.peek();
}

Batch* Product::removeNextBatch() {
    if (usesLifo()) return lifoStack.isEmpty() ? nullptr : lifoStack.pop();
    return fifoQueue.isEmpty() ? nullptr : fifoQueue.dequeue();
}

void Product::batchesInIssueOrder(DynamicArray<Batch*>& out) const {
    DynamicArray<Batch*> all;
    if (usesLifo()) lifoStack.toArray(all);     // top to bottom
    else fifoQueue.toArray(all);                // front to back
    for (int i = 0; i < all.size(); i++)
        if (all[i]->isActive()) out.add(all[i]);
}

int Product::recalculateQty() {
    DynamicArray<Batch*> active;
    batchesInIssueOrder(active);
    availableQty = 0;
    for (int i = 0; i < active.size(); i++) availableQty += active[i]->remainingQty;
    return availableQty;
}
