#ifndef INVENTORY_H
#define INVENTORY_H

#include <string>
#include "AlertCenter.h"
#include "Batch.h"
#include "Date.h"
#include "DynamicArray.h"
#include "ExpiryTracker.h"
#include "MovementLog.h"
#include "ProductCatalog.h"
#include "StockMovement.h"

// Summary of a load from files (shown to the user after loading).
class LoadSummary {
public:
    int products, batches, movements, alerts, skipped;
    bool foundFiles;
    DynamicArray<std::string> problems;   // first few problems found in the files

    LoadSummary() : products(0), batches(0), movements(0), alerts(0), skipped(0), foundFiles(false) {}
    void addProblem(const std::string& file, int line, const std::string& why);
};

// The facade of the system: the console menu talks only to this class.
// It coordinates the catalog (AVL + hash), the expiry heap, the alert queue
// and the movement log, and it owns every Batch object.
class Inventory {
public:
    Inventory();
    ~Inventory();

    Inventory(const Inventory&) = delete;
    Inventory& operator=(const Inventory&) = delete;

    // ----- date (a simulated date lets us demonstrate expiry) -----
    Date today() const;
    void setSimulatedDate(const Date& date) { simulatedDate = date; }
    void useSystemDate() { simulatedDate = Date(); }
    bool usingSimulatedDate() const { return simulatedDate.isSet(); }

    // ----- products -----
    Product* addProduct(const std::string& sku, const std::string& name, const std::string& barcode,
                        const std::string& category, ProductType type, const std::string& unit,
                        double unitPrice, int reorderLevel);
    void updateProduct(Product* product, const std::string& name, const std::string& category,
                       const std::string& unit, double unitPrice, int reorderLevel);
    void removeProduct(const std::string& sku);
    Product* findBySku(const std::string& sku);
    Product* findByBarcode(const std::string& barcode);
    Product* findByCode(const std::string& code);   // accepts a SKU or a barcode

    // ----- stock -----
    Batch* stockIn(const std::string& sku, int qty, const Date& expiry, const std::string& bin);
    StockOutResult stockOut(const std::string& sku, int qty, const std::string& note);
    int runExpirySweep(DynamicArray<Batch*>* writtenOff);
    Batch* nextToExpire();
    void upcomingExpiries(int count, DynamicArray<Batch*>& out);
    void expiringWithin(int days, DynamicArray<Batch*>& out);

    // ----- access for reports and statistics -----
    ProductCatalog& catalog() { return products; }
    AlertCenter& alerts() { return alertCenter; }
    MovementLog& log() { return movementLog; }
    ExpiryTracker& expiry() { return expiryTracker; }
    int batchCount() const { return allBatches.size(); }
    int activeBatchCount() const;

    // ----- files (implemented in InventoryStorage.cpp) -----
    // prefix is put in front of every file name (the self-test uses "selftest_").
    bool save(const std::string& folder, std::string& error, const std::string& prefix = "");
    LoadSummary load(const std::string& folder, const std::string& prefix = "");
    void clearAll();
    static bool hasDataFiles(const std::string& folder, const std::string& prefix = "");

    // Validation rules shared by the menu and the file loader.
    static std::string normaliseSku(const std::string& raw);   // trims + upper case, throws if invalid
    static void validateBarcode(const std::string& barcode);

private:
    ProductCatalog products;
    ExpiryTracker expiryTracker;
    AlertCenter alertCenter;
    MovementLog movementLog;
    DynamicArray<Batch*> allBatches;     // owner of every Batch object
    int nextBatchNumber;
    Date simulatedDate;

    std::string timestamp() const;
    Product* requireProduct(const std::string& sku);
};

#endif
