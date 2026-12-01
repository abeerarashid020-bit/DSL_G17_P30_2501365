#ifndef STOCK_MOVEMENT_H
#define STOCK_MOVEMENT_H

#include <string>
#include "DynamicArray.h"
#include "Types.h"

// How many units of one batch were used by a movement.
class Allocation {
public:
    std::string batchId;
    int qty;

    Allocation() : qty(0) {}
    Allocation(const std::string& id, int q) : batchId(id), qty(q) {}
};

// One line of the audit log: a stock in, a stock out or an expiry write-off.
// A stock out that used two batches has two allocations.
class StockMovement {
public:
    std::string movementId;
    MovementType type;
    std::string sku;
    int totalQty;
    std::string timestamp;
    std::string note;
    DynamicArray<Allocation> allocations;

    StockMovement(const std::string& id, MovementType t, const std::string& productSku,
                  const std::string& time, const std::string& text)
        : movementId(id), type(t), sku(productSku), totalQty(0), timestamp(time), note(text) {}

    void addAllocation(const std::string& batchId, int qty) {
        allocations.add(Allocation(batchId, qty));
        totalQty += qty;
    }
};

// Result returned by a successful stock out (shown to the user).
class StockOutResult {
public:
    std::string sku;
    int requested;
    int remainingAfter;
    DynamicArray<Allocation> allocations;

    StockOutResult() : requested(0), remainingAfter(0) {}
};

#endif
