#ifndef ALERT_CENTER_H
#define ALERT_CENTER_H

#include <string>
#include "Alert.h"
#include "DynamicArray.h"
#include "LinkedQueue.h"
#include "Product.h"

// Creates alerts and keeps them in a FIFO queue, so the user always sees the
// oldest unread alert first.
class AlertCenter {
public:
    AlertCenter() : nextNumber(1) {}

    void raise(AlertType type, const std::string& sku, const std::string& batchId,
               const std::string& message, const std::string& time);

    // Checks the product's quantity against its reorder level. An alert is
    // only raised when the situation gets WORSE (normal -> low -> out of stock),
    // so the user is not flooded with the same alert after every stock out.
    // Returns true if a new alert was queued.
    bool evaluateStock(Product* product, const std::string& time);
    static int levelFor(const Product* product);   // 0 normal, 1 low, 2 out of stock

    void pendingList(DynamicArray<Alert>& out) const { pending.toArray(out); }
    bool acknowledgeOldest(Alert& out);
    int acknowledgeAll();
    int pendingCount() const { return pending.size(); }

    void restore(const Alert& alert) { pending.enqueue(alert); }   // used when loading
    void clear() { pending.clear(); }
    int getNextNumber() const { return nextNumber; }
    void setNextNumber(int n) { if (n > nextNumber) nextNumber = n; }
    void resetNumbering() { nextNumber = 1; }

private:
    LinkedQueue<Alert> pending;
    int nextNumber;
};

#endif
