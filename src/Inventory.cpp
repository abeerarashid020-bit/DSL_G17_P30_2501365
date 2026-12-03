#include "../include/Inventory.h"
#include "../include/AppError.h"
#include "../include/IdUtil.h"
#include "../include/TextUtil.h"

static const int MAX_QTY = 1000000;          // largest quantity in one stock in / stock out
static const int MAX_TOTAL_QTY = 1000000000; // largest quantity a product may hold

void LoadSummary::addProblem(const std::string& file, int line, const std::string& why) {
    skipped++;
    if (problems.size() < 8) problems.add(file + " line " + std::to_string(line) + ": " + why);
}

Inventory::Inventory() : nextBatchNumber(1) {}

Inventory::~Inventory() {
    for (int i = 0; i < allBatches.size(); i++) delete allBatches[i];
}

Date Inventory::today() const {
    return simulatedDate.isSet() ? simulatedDate : Date::systemToday();
}

std::string Inventory::timestamp() const {
    return today().toString() + " " + TextUtil::currentTime();
}

// ------------------------------------------------------------ validation

std::string Inventory::normaliseSku(const std::string& raw) {
    std::string sku = TextUtil::toUpper(TextUtil::trim(raw));
    if (sku.length() < 3 || sku.length() > 20) throw AppError("SKU must be 3 to 20 characters");
    for (int i = 0; i < (int)sku.length(); i++) {
        char c = sku[i];
        bool ok = (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '_';
        if (!ok) throw AppError("SKU may only contain letters, digits, '-' and '_'");
    }
    return sku;
}

void Inventory::validateBarcode(const std::string& barcode) {
    if (!TextUtil::isDigits(barcode) || barcode.length() < 8 || barcode.length() > 14)
        throw AppError("Barcode must be 8 to 14 digits");
}

static std::string requireText(const std::string& raw, const std::string& field, int maxLen) {
    std::string s = TextUtil::cleanField(raw);
    if (s.empty()) throw AppError(field + " cannot be empty");
    if ((int)s.length() > maxLen) throw AppError(field + " is too long (max " + std::to_string(maxLen) + ")");
    return s;
}

static void checkPriceAndReorder(double unitPrice, int reorderLevel) {
    if (unitPrice < 0 || unitPrice > 10000000) throw AppError("Unit price must be between 0 and 10,000,000");
    if (reorderLevel < 0 || reorderLevel > MAX_QTY) throw AppError("Reorder level must be between 0 and 1,000,000");
}

// ------------------------------------------------------------ products

Product* Inventory::addProduct(const std::string& rawSku, const std::string& name, const std::string& rawBarcode,
                               const std::string& category, ProductType type, const std::string& unit,
                               double unitPrice, int reorderLevel) {
    std::string sku = normaliseSku(rawSku);
    std::string barcode = TextUtil::trim(rawBarcode);
    validateBarcode(barcode);
    std::string cleanName = requireText(name, "Name", 40);
    std::string cleanCategory = requireText(category, "Category", 20);
    std::string cleanUnit = requireText(unit, "Unit", 10);
    checkPriceAndReorder(unitPrice, reorderLevel);

    Product* p = new Product(sku, cleanName, barcode, cleanCategory, type, cleanUnit, unitPrice, reorderLevel);
    try {
        products.add(p);              // throws on duplicate SKU or barcode
    } catch (const AppError&) {
        delete p;                     // nothing was inserted, so free it
        throw;
    }
    p->setAlertLevel(AlertCenter::levelFor(p));   // a new product has no stock yet: no alert
    return p;
}

void Inventory::updateProduct(Product* product, const std::string& name, const std::string& category,
                              const std::string& unit, double unitPrice, int reorderLevel) {
    std::string cleanName = requireText(name, "Name", 40);
    std::string cleanCategory = requireText(category, "Category", 20);
    std::string cleanUnit = requireText(unit, "Unit", 10);
    checkPriceAndReorder(unitPrice, reorderLevel);
    product->setName(cleanName);
    product->setCategory(cleanCategory);
    product->setUnit(cleanUnit);
    product->setUnitPrice(unitPrice);
    product->setReorderLevel(reorderLevel);
    if (AlertCenter::levelFor(product) < product->getAlertLevel())
        product->setAlertLevel(AlertCenter::levelFor(product));
    alertCenter.evaluateStock(product, timestamp());     // a higher reorder level may trigger an alert
}

void Inventory::removeProduct(const std::string& rawSku) {
    std::string sku = normaliseSku(rawSku);
    Product* p = requireProduct(sku);
    // Its batches are marked DISCARDED; the expiry heap drops them lazily.
    DynamicArray<Batch*> active;
    p->batchesInIssueOrder(active);
    for (int i = 0; i < active.size(); i++) active[i]->status = BatchStatus::DISCARDED;
    products.remove(sku);
}

Product* Inventory::findBySku(const std::string& sku) {
    return products.findBySku(TextUtil::toUpper(TextUtil::trim(sku)));
}

Product* Inventory::findByBarcode(const std::string& barcode) {
    return products.findByBarcode(TextUtil::trim(barcode));
}

Product* Inventory::findByCode(const std::string& code) {
    std::string c = TextUtil::trim(code);
    if (TextUtil::isDigits(c) && c.length() >= 8) {        // looks like a barcode: hash lookup first
        Product* p = findByBarcode(c);
        if (p != nullptr) return p;
    }
    return findBySku(c);                                     // otherwise AVL search by SKU
}

Product* Inventory::requireProduct(const std::string& sku) {
    Product* p = findBySku(sku);
    if (p == nullptr) throw AppError("No product with SKU " + TextUtil::toUpper(TextUtil::trim(sku)));
    return p;
}

// ------------------------------------------------------------ stock in / out

Batch* Inventory::stockIn(const std::string& sku, int qty, const Date& expiry, const std::string& bin) {
    Product* p = requireProduct(sku);
    if (qty <= 0 || qty > MAX_QTY) throw AppError("Quantity must be between 1 and 1,000,000");
    if (p->getAvailableQty() > MAX_TOTAL_QTY - qty) throw AppError("Quantity too large for this product");
    Date now = today();
    if (p->getType() == ProductType::PERISHABLE && !expiry.isSet())
        throw AppError("An expiry date is required for perishable products");
    if (expiry.isSet() && expiry < now) throw AppError("This batch has already expired (" + expiry.toString() + ")");

    runExpirySweep(nullptr);                       // keep stock figures up to date

    std::string binLocation = TextUtil::cleanField(bin);
    if (binLocation.empty()) binLocation = "-";
    Batch* b = new Batch(IdUtil::make("B", nextBatchNumber++), p->getSku(), qty, now, expiry, binLocation);
    allBatches.add(b);
    p->addBatch(b);                                // PERISHABLE/GENERAL: enqueue, STACKED_BIN: push
    expiryTracker.registerBatch(b);                // heap insert if it has an expiry date

    StockMovement* m = movementLog.create(MovementType::STOCK_IN, p->getSku(), timestamp(), "Received");
    m->addAllocation(b->batchId, qty);
    alertCenter.evaluateStock(p, timestamp());     // resets the alert level if stock is healthy again
    return b;
}

StockOutResult Inventory::stockOut(const std::string& sku, int qty, const std::string& note) {
    Product* p = requireProduct(sku);
    if (qty <= 0 || qty > MAX_QTY) throw AppError("Quantity must be between 1 and 1,000,000");

    runExpirySweep(nullptr);                       // expired stock must never be issued

    // Atomic rule: check BEFORE touching any batch, so a failed request changes nothing.
    if (p->getAvailableQty() < qty)
        throw AppError("Not enough stock: requested " + std::to_string(qty) + ", available " +
                       std::to_string(p->getAvailableQty()));

    std::string reason = TextUtil::cleanField(note);
    if (reason.empty()) reason = "Issued";
    StockMovement* m = movementLog.create(MovementType::STOCK_OUT, p->getSku(), timestamp(), reason);
    StockOutResult result;
    result.sku = p->getSku();
    result.requested = qty;

    int remaining = qty;
    while (remaining > 0) {
        Batch* b = p->peekNextBatch();             // queue front (FIFO) or stack top (LIFO)
        if (b == nullptr) throw AppError("Internal error: batch quantities do not match the product total");
        int take = (b->remainingQty < remaining) ? b->remainingQty : remaining;
        b->remainingQty -= take;
        remaining -= take;
        p->reduceQty(take);
        m->addAllocation(b->batchId, take);
        result.allocations.add(Allocation(b->batchId, take));
        if (b->remainingQty == 0) {
            b->status = BatchStatus::DEPLETED;
            p->removeNextBatch();                  // dequeue or pop the used-up batch
        }
    }
    result.remainingAfter = p->getAvailableQty();
    alertCenter.evaluateStock(p, timestamp());
    return result;
}

// Removes every batch whose expiry date has passed: it is written off from
// stock, logged and an EXPIRED alert is queued. Returns how many batches.
int Inventory::runExpirySweep(DynamicArray<Batch*>* writtenOff) {
    DynamicArray<Batch*> expired;
    expiryTracker.extractExpired(today(), expired);
    for (int i = 0; i < expired.size(); i++) {
        Batch* b = expired[i];
        Product* p = products.findBySku(b->sku);
        int lost = b->remainingQty;
        b->status = BatchStatus::EXPIRED;
        b->remainingQty = 0;
        if (p == nullptr) continue;
        p->reduceQty(lost);
        StockMovement* m = movementLog.create(MovementType::EXPIRY_WRITE_OFF, p->getSku(), timestamp(),
                                              "Expired on " + b->expiryDate.toString());
        m->addAllocation(b->batchId, lost);
        alertCenter.raise(AlertType::EXPIRED, p->getSku(), b->batchId,
                          "Batch " + b->batchId + " of " + p->getName() + " expired (" + std::to_string(lost) +
                              " written off)",
                          timestamp());
        alertCenter.evaluateStock(p, timestamp());
        if (writtenOff != nullptr) writtenOff->add(b);
    }
    return expired.size();
}

Batch* Inventory::nextToExpire() {
    runExpirySweep(nullptr);
    return expiryTracker.peekNext();
}

void Inventory::upcomingExpiries(int count, DynamicArray<Batch*>& out) {
    runExpirySweep(nullptr);
    expiryTracker.upcoming(count, out);
}

void Inventory::expiringWithin(int days, DynamicArray<Batch*>& out) {
    runExpirySweep(nullptr);
    expiryTracker.expiringWithin(today(), days, out);
}

int Inventory::activeBatchCount() const {
    int n = 0;
    for (int i = 0; i < allBatches.size(); i++)
        if (allBatches[i]->isActive()) n++;
    return n;
}

void Inventory::clearAll() {
    products.clear();
    expiryTracker.clear();
    alertCenter.clear();
    alertCenter.resetNumbering();
    movementLog.clear();
    movementLog.resetNumbering();
    for (int i = 0; i < allBatches.size(); i++) delete allBatches[i];
    allBatches.clear();
    nextBatchNumber = 1;
}
