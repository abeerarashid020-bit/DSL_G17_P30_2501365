#ifndef PRODUCT_H
#define PRODUCT_H

#include <string>
#include "Batch.h"
#include "DynamicArray.h"
#include "LinkedQueue.h"
#include "LinkedStack.h"
#include "Types.h"

// A kind of item stored in the warehouse (not a physical quantity).
// Each product owns two batch containers:
//   fifoQueue - used by PERISHABLE and GENERAL products (oldest batch first)
//   lifoStack - used by STACKED_BIN products (newest batch first)
// Only the container that matches the product type is ever used. The choice
// is made in ONE place, usesLifo(), inside the three helper methods.
class Product {
public:
    Product(const std::string& sku, const std::string& name, const std::string& barcode,
            const std::string& category, ProductType type, const std::string& unit,
            double unitPrice, int reorderLevel);

    // ----- the FIFO / LIFO policy -----
    bool usesLifo() const { return type == ProductType::STACKED_BIN; }
    void addBatch(Batch* batch);          // enqueue or push, adds to availableQty
    Batch* peekNextBatch();               // next batch to issue (skips used-up / expired ones)
    Batch* removeNextBatch();             // dequeue or pop
    void batchesInIssueOrder(DynamicArray<Batch*>& out) const;   // active batches only

    // ----- quantity -----
    int getAvailableQty() const { return availableQty; }
    void reduceQty(int qty) { availableQty -= qty; }
    int recalculateQty();                 // rebuilds availableQty from the active batches
    double stockValue() const { return availableQty * unitPrice; }

    // alert level: 0 = normal, 1 = low stock alert sent, 2 = out of stock alert sent
    int getAlertLevel() const { return alertLevel; }
    void setAlertLevel(int level) { alertLevel = level; }

    // ----- getters / setters -----
    const std::string& getSku() const { return sku; }
    const std::string& getName() const { return name; }
    const std::string& getBarcode() const { return barcode; }
    const std::string& getCategory() const { return category; }
    ProductType getType() const { return type; }
    const std::string& getUnit() const { return unit; }
    double getUnitPrice() const { return unitPrice; }
    int getReorderLevel() const { return reorderLevel; }

    void setName(const std::string& v) { name = v; }
    void setCategory(const std::string& v) { category = v; }
    void setUnit(const std::string& v) { unit = v; }
    void setUnitPrice(double v) { unitPrice = v; }
    void setReorderLevel(int v) { reorderLevel = v; }

private:
    std::string sku;
    std::string name;
    std::string barcode;
    std::string category;
    ProductType type;
    std::string unit;
    double unitPrice;
    int reorderLevel;
    int availableQty;
    int alertLevel;

    LinkedQueue<Batch*> fifoQueue;
    LinkedStack<Batch*> lifoStack;
};

#endif
