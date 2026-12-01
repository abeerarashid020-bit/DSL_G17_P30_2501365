#include "../include/AlertCenter.h"
#include "../include/IdUtil.h"

void AlertCenter::raise(AlertType type, const std::string& sku, const std::string& batchId,
                        const std::string& message, const std::string& time) {
    std::string id = IdUtil::make("A", nextNumber++);
    pending.enqueue(Alert(id, type, sku, batchId, message, time));
}

int AlertCenter::levelFor(const Product* product) {
    if (product->getAvailableQty() == 0) return 2;
    if (product->getAvailableQty() <= product->getReorderLevel()) return 1;
    return 0;
}

bool AlertCenter::evaluateStock(Product* product, const std::string& time) {
    int newLevel = levelFor(product);
    int oldLevel = product->getAlertLevel();
    product->setAlertLevel(newLevel);
    if (newLevel <= oldLevel) return false;          // not worse than before: no new alert

    std::string qty = std::to_string(product->getAvailableQty());
    if (newLevel == 2) {
        raise(AlertType::OUT_OF_STOCK, product->getSku(), "",
              product->getName() + " is out of stock", time);
    } else {
        raise(AlertType::LOW_STOCK, product->getSku(), "",
              product->getName() + " is low: " + qty + " left (reorder level " +
                  std::to_string(product->getReorderLevel()) + ")",
              time);
    }
    return true;
}

bool AlertCenter::acknowledgeOldest(Alert& out) {
    if (pending.isEmpty()) return false;
    out = pending.dequeue();
    return true;
}

int AlertCenter::acknowledgeAll() {
    int n = pending.size();
    pending.clear();
    return n;
}
