#ifndef BATCH_H
#define BATCH_H

#include <string>
#include "Date.h"
#include "Types.h"

// One delivery (receipt) of a product. A Batch object is created once and
// shared by pointer: the product's queue/stack and the expiry min-heap point
// to the SAME object, so changing remainingQty is seen everywhere.
// All Batch objects are owned (and deleted) by the Inventory class.
class Batch {
public:
    std::string batchId;
    std::string sku;
    int initialQty;
    int remainingQty;
    Date receivedDate;
    Date expiryDate;          // not set = no expiry
    std::string binLocation;
    BatchStatus status;

    Batch(const std::string& id, const std::string& productSku, int qty,
          const Date& received, const Date& expiry, const std::string& bin)
        : batchId(id), sku(productSku), initialQty(qty), remainingQty(qty),
          receivedDate(received), expiryDate(expiry), binLocation(bin),
          status(BatchStatus::ACTIVE) {}

    bool isActive() const { return status == BatchStatus::ACTIVE && remainingQty > 0; }
    bool hasExpiry() const { return expiryDate.isSet(); }

    // A batch is expired once the day AFTER its expiry date starts.
    bool isExpiredOn(const Date& today) const { return hasExpiry() && expiryDate < today; }
};

#endif
