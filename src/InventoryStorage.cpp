// Saving and loading the inventory as plain CSV files.
//   products.csv  : sku,name,barcode,category,type,unit,unitPrice,reorderLevel
//   batches.csv   : batchId,sku,initialQty,remainingQty,receivedDate,expiryDate,binLocation,status
//   movements.csv : movementId,type,sku,batchId,qty,timestamp,note   (one row per batch used)
//   alerts.csv    : alertId,type,sku,batchId,message,createdAt       (pending alerts, oldest first)
//   config.txt    : id counters and the simulated date
// Loading never trusts the file: every row is validated and bad rows are
// skipped and reported instead of crashing the program.

#include <fstream>
#include "../include/AppError.h"
#include "../include/HashTable.h"
#include "../include/IdUtil.h"
#include "../include/Inventory.h"
#include "../include/MergeSort.h"
#include "../include/TextUtil.h"

static const int MAX_BATCH_QTY = 1000000;

static std::string pathOf(const std::string& folder, const std::string& file) {
    if (folder.empty()) return file;
    char last = folder[folder.length() - 1];
    if (last == '/' || last == '\\') return folder + file;
    return folder + "/" + file;
}

// Reads one line and removes a Windows '\r' and a UTF-8 byte order mark.
static bool readLine(std::ifstream& in, std::string& line, bool firstLine) {
    if (!std::getline(in, line)) return false;
    if (firstLine && line.length() >= 3 && (unsigned char)line[0] == 0xEF && (unsigned char)line[1] == 0xBB &&
        (unsigned char)line[2] == 0xBF)
        line = line.substr(3);
    if (!line.empty() && line[line.length() - 1] == '\r') line = line.substr(0, line.length() - 1);
    return true;
}

static bool isHeader(const DynamicArray<std::string>& fields, const std::string& firstColumn) {
    return fields.size() > 0 && TextUtil::toLower(fields[0]) == firstColumn;
}

// Batches are put back into their queue/stack oldest first, so the queue
// front is the oldest batch and the stack top is the newest one.
static int compareReceived(Batch* const& a, Batch* const& b) {
    long ra = a->receivedDate.toDayNumber(), rb = b->receivedDate.toDayNumber();
    if (ra != rb) return ra < rb ? -1 : 1;
    if (a->batchId == b->batchId) return 0;
    return a->batchId < b->batchId ? -1 : 1;
}

// ------------------------------------------------------------ save

bool Inventory::save(const std::string& folder, std::string& error, const std::string& prefix) {
    std::ofstream prod(pathOf(folder, prefix + "products.csv").c_str());
    std::ofstream bat(pathOf(folder, prefix + "batches.csv").c_str());
    std::ofstream mov(pathOf(folder, prefix + "movements.csv").c_str());
    std::ofstream alr(pathOf(folder, prefix + "alerts.csv").c_str());
    std::ofstream cfg(pathOf(folder, prefix + "config.txt").c_str());
    if (!prod || !bat || !mov || !alr || !cfg) {
        error = "Cannot write to folder '" + folder + "' (does it exist?)";
        return false;
    }

    prod << "sku,name,barcode,category,type,unit,unitPrice,reorderLevel\n";
    DynamicArray<Product*> list;
    products.listAll(list);
    for (int i = 0; i < list.size(); i++) {
        Product* p = list[i];
        prod << p->getSku() << ',' << p->getName() << ',' << p->getBarcode() << ',' << p->getCategory() << ','
             << Types::name(p->getType()) << ',' << p->getUnit() << ',' << TextUtil::money(p->getUnitPrice()) << ','
             << p->getReorderLevel() << '\n';
    }

    bat << "batchId,sku,initialQty,remainingQty,receivedDate,expiryDate,binLocation,status\n";
    for (int i = 0; i < allBatches.size(); i++) {
        Batch* b = allBatches[i];
        if (products.findBySku(b->sku) == nullptr) continue;    // product was removed
        bat << b->batchId << ',' << b->sku << ',' << b->initialQty << ',' << b->remainingQty << ','
            << b->receivedDate.toString() << ',' << b->expiryDate.toString() << ',' << b->binLocation << ','
            << Types::name(b->status) << '\n';
    }

    mov << "movementId,type,sku,batchId,qty,timestamp,note\n";
    const DynamicArray<StockMovement*>& moves = movementLog.all();
    for (int i = 0; i < moves.size(); i++) {
        StockMovement* m = moves[i];
        for (int j = 0; j < m->allocations.size(); j++) {
            mov << m->movementId << ',' << Types::name(m->type) << ',' << m->sku << ',' << m->allocations[j].batchId
                << ',' << m->allocations[j].qty << ',' << m->timestamp << ',' << m->note << '\n';
        }
    }

    alr << "alertId,type,sku,batchId,message,createdAt\n";
    DynamicArray<Alert> pending;
    alertCenter.pendingList(pending);
    for (int i = 0; i < pending.size(); i++) {
        const Alert& a = pending[i];
        alr << a.alertId << ',' << Types::name(a.type) << ',' << a.sku << ',' << a.batchId << ','
            << TextUtil::cleanField(a.message) << ',' << a.createdAt << '\n';
    }

    cfg << "nextBatchNumber=" << nextBatchNumber << '\n';
    cfg << "nextMovementNumber=" << movementLog.getNextNumber() << '\n';
    cfg << "nextAlertNumber=" << alertCenter.getNextNumber() << '\n';
    cfg << "simulatedDate=" << simulatedDate.toString() << '\n';

    if (!prod || !bat || !mov || !alr || !cfg) {
        error = "Error while writing the data files";
        return false;
    }
    return true;
}

// ------------------------------------------------------------ load

bool Inventory::hasDataFiles(const std::string& folder, const std::string& prefix) {
    std::ifstream test(pathOf(folder, prefix + "products.csv").c_str());
    return (bool)test;
}

LoadSummary Inventory::load(const std::string& folder, const std::string& prefix) {
    LoadSummary summary;
    clearAll();
    simulatedDate = Date();

    // ---- config.txt (optional) ----
    std::ifstream cfg(pathOf(folder, prefix + "config.txt").c_str());
    std::string line;
    bool first = true;
    while (cfg && readLine(cfg, line, first)) {
        first = false;
        int eq = (int)line.find('=');
        if (eq <= 0) continue;
        std::string key = TextUtil::trim(line.substr(0, eq));
        std::string value = TextUtil::trim(line.substr(eq + 1));
        int number = 0;
        if (key == "simulatedDate") {
            Date d;
            if (Date::parse(value, d)) simulatedDate = d;
        } else if (TextUtil::parseInt(value, number) && number > 0) {
            if (key == "nextBatchNumber") nextBatchNumber = number;
            else if (key == "nextMovementNumber") movementLog.setNextNumber(number);
            else if (key == "nextAlertNumber") alertCenter.setNextNumber(number);
        }
    }

    // ---- products.csv ----
    std::ifstream prod(pathOf(folder, prefix + "products.csv").c_str());
    if (!prod) return summary;            // no data yet: start with an empty warehouse
    summary.foundFiles = true;
    int lineNo = 0;
    first = true;
    while (readLine(prod, line, first)) {
        lineNo++;
        DynamicArray<std::string> f;
        TextUtil::splitCsv(line, f);
        if (TextUtil::trim(line).empty() || (first && isHeader(f, "sku"))) {
            first = false;
            continue;
        }
        first = false;
        if (f.size() < 8) {
            summary.addProblem("products.csv", lineNo, "expected 8 fields");
            continue;
        }
        ProductType type;
        double price = 0;
        int reorder = 0;
        if (!Types::parse(TextUtil::toUpper(f[4]), type)) {
            summary.addProblem("products.csv", lineNo, "unknown type '" + f[4] + "'");
            continue;
        }
        if (!TextUtil::parseDouble(f[6], price) || !TextUtil::parseInt(f[7], reorder)) {
            summary.addProblem("products.csv", lineNo, "bad price or reorder level");
            continue;
        }
        try {
            addProduct(f[0], f[1], f[2], f[3], type, f[5], price, reorder);
            summary.products++;
        } catch (const AppError& e) {
            summary.addProblem("products.csv", lineNo, e.what());
        }
    }

    // ---- batches.csv ----
    std::ifstream bat(pathOf(folder, prefix + "batches.csv").c_str());
    HashTable<int> seenBatchIds;          // detects duplicate batch ids in O(1)
    DynamicArray<Batch*> active;
    lineNo = 0;
    first = true;
    while (bat && readLine(bat, line, first)) {
        lineNo++;
        DynamicArray<std::string> f;
        TextUtil::splitCsv(line, f);
        if (TextUtil::trim(line).empty() || (first && isHeader(f, "batchid"))) {
            first = false;
            continue;
        }
        first = false;
        if (f.size() < 8) {
            summary.addProblem("batches.csv", lineNo, "expected 8 fields");
            continue;
        }
        std::string id = TextUtil::toUpper(f[0]);
        Product* p = findBySku(f[1]);
        int initial = 0, remaining = 0;
        Date received, expiry;
        BatchStatus status;
        if (id.empty() || seenBatchIds.contains(id)) {
            summary.addProblem("batches.csv", lineNo, "missing or duplicate batch id");
            continue;
        }
        if (p == nullptr) {
            summary.addProblem("batches.csv", lineNo, "unknown SKU '" + f[1] + "'");
            continue;
        }
        if (!TextUtil::parseInt(f[2], initial) || !TextUtil::parseInt(f[3], remaining) || initial <= 0 ||
            initial > MAX_BATCH_QTY || remaining < 0 || remaining > initial) {
            summary.addProblem("batches.csv", lineNo, "bad quantities");
            continue;
        }
        if (!Date::parse(f[4], received) || (!f[5].empty() && !Date::parse(f[5], expiry))) {
            summary.addProblem("batches.csv", lineNo, "bad date (use YYYY-MM-DD)");
            continue;
        }
        if (!Types::parse(TextUtil::toUpper(f[7]), status)) {
            summary.addProblem("batches.csv", lineNo, "unknown status '" + f[7] + "'");
            continue;
        }
        if (status == BatchStatus::ACTIVE && p->getType() == ProductType::PERISHABLE && !expiry.isSet()) {
            summary.addProblem("batches.csv", lineNo, "perishable batch without expiry date");
            continue;
        }
        if (status == BatchStatus::ACTIVE && p->getAvailableQty() > 1000000000 - remaining) {
            summary.addProblem("batches.csv", lineNo, "product quantity too large");
            continue;
        }
        Batch* b = new Batch(id, p->getSku(), initial, received, expiry, f[6].empty() ? "-" : f[6]);
        b->remainingQty = remaining;
        b->status = (status == BatchStatus::ACTIVE && remaining == 0) ? BatchStatus::DEPLETED : status;
        if (b->status == BatchStatus::DEPLETED) b->remainingQty = 0;
        allBatches.add(b);
        seenBatchIds.put(id, 1);
        if (b->isActive()) active.add(b);
        int n = IdUtil::numberOf(id, "B");
        if (n >= nextBatchNumber) nextBatchNumber = n + 1;
        summary.batches++;
    }
    MergeSort<Batch*>::sort(active, compareReceived);
    for (int i = 0; i < active.size(); i++) {
        Product* p = findBySku(active[i]->sku);
        p->addBatch(active[i]);
    }
    expiryTracker.rebuild(active);        // heapify: O(m)

    // ---- movements.csv (rows with the same id belong to one movement) ----
    std::ifstream mov(pathOf(folder, prefix + "movements.csv").c_str());
    StockMovement* current = nullptr;
    lineNo = 0;
    first = true;
    while (mov && readLine(mov, line, first)) {
        lineNo++;
        DynamicArray<std::string> f;
        TextUtil::splitCsv(line, f);
        if (TextUtil::trim(line).empty() || (first && isHeader(f, "movementid"))) {
            first = false;
            continue;
        }
        first = false;
        MovementType type;
        int qty = 0;
        if (f.size() < 7 || f[0].empty() || !Types::parse(TextUtil::toUpper(f[1]), type) ||
            !TextUtil::parseInt(f[4], qty) || qty <= 0) {
            summary.addProblem("movements.csv", lineNo, "bad movement row");
            continue;
        }
        if (current == nullptr || current->movementId != f[0]) {
            current = new StockMovement(f[0], type, TextUtil::toUpper(f[2]), f[5], f[6]);
            movementLog.append(current);
            summary.movements++;
            int n = IdUtil::numberOf(f[0], "M");
            if (n >= movementLog.getNextNumber()) movementLog.setNextNumber(n + 1);
        }
        current->addAllocation(TextUtil::toUpper(f[3]), qty);
    }

    // ---- alerts.csv ----
    std::ifstream alr(pathOf(folder, prefix + "alerts.csv").c_str());
    lineNo = 0;
    first = true;
    while (alr && readLine(alr, line, first)) {
        lineNo++;
        DynamicArray<std::string> f;
        TextUtil::splitCsv(line, f);
        if (TextUtil::trim(line).empty() || (first && isHeader(f, "alertid"))) {
            first = false;
            continue;
        }
        first = false;
        AlertType type;
        if (f.size() < 6 || f[0].empty() || !Types::parse(TextUtil::toUpper(f[1]), type)) {
            summary.addProblem("alerts.csv", lineNo, "bad alert row");
            continue;
        }
        alertCenter.restore(Alert(f[0], type, f[2], f[3], f[4], f[5]));
        summary.alerts++;
        int n = IdUtil::numberOf(f[0], "A");
        if (n >= alertCenter.getNextNumber()) alertCenter.setNextNumber(n + 1);
    }

    // Alert levels are restored silently (no alert storm after loading).
    DynamicArray<Product*> list;
    products.listAll(list);
    for (int i = 0; i < list.size(); i++) list[i]->setAlertLevel(AlertCenter::levelFor(list[i]));
    return summary;
}
