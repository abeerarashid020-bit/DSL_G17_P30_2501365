#include "../include/MovementLog.h"
#include "../include/IdUtil.h"

StockMovement* MovementLog::create(MovementType type, const std::string& sku, const std::string& time,
                                   const std::string& note) {
    StockMovement* m = new StockMovement(IdUtil::make("M", nextNumber++), type, sku, time, note);
    entries.add(m);
    return m;
}

void MovementLog::forSku(const std::string& sku, int maxCount, DynamicArray<StockMovement*>& out) const {
    // walk backwards so the newest movements come first
    for (int i = entries.size() - 1; i >= 0 && out.size() < maxCount; i--)
        if (entries[i]->sku == sku) out.add(entries[i]);
}

void MovementLog::clear() {
    for (int i = 0; i < entries.size(); i++) delete entries[i];
    entries.clear();
}
