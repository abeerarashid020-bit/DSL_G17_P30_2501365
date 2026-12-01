#ifndef MOVEMENT_LOG_H
#define MOVEMENT_LOG_H

#include <string>
#include "DynamicArray.h"
#include "StockMovement.h"

// Append-only audit log of every stock change, kept in a dynamic array in
// the order the changes happened. The log owns its StockMovement objects.
class MovementLog {
public:
    MovementLog() : nextNumber(1) {}
    ~MovementLog() { clear(); }

    MovementLog(const MovementLog&) = delete;
    MovementLog& operator=(const MovementLog&) = delete;

    StockMovement* create(MovementType type, const std::string& sku, const std::string& time,
                          const std::string& note);
    void append(StockMovement* movement) { entries.add(movement); }   // used when loading
    void forSku(const std::string& sku, int maxCount, DynamicArray<StockMovement*>& out) const;   // newest first
    const DynamicArray<StockMovement*>& all() const { return entries; }
    int size() const { return entries.size(); }
    void clear();

    int getNextNumber() const { return nextNumber; }
    void setNextNumber(int n) { if (n > nextNumber) nextNumber = n; }
    void resetNumbering() { nextNumber = 1; }

private:
    DynamicArray<StockMovement*> entries;
    int nextNumber;
};

#endif
