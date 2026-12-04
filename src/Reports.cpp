// Reports, data menu and statistics of the console interface.
// Every sorted report uses our own MergeSort.

#include <cmath>
#include <iostream>
#include "../include/AppError.h"
#include "../include/Comparators.h"
#include "../include/ConsoleUI.h"
#include "../include/Input.h"
#include "../include/MergeSort.h"
#include "../include/TextUtil.h"

using std::cout;
using std::string;

string ConsoleUI::productHeader() {
    return "  " + TextUtil::padRight("SKU", 12) + TextUtil::padRight("Name", 25) + TextUtil::padRight("Type", 12) +
           TextUtil::padLeft("Qty", 8) + TextUtil::padLeft("Reorder", 9) + TextUtil::padLeft("Price", 11) +
           TextUtil::padLeft("Value", 14);
}

string ConsoleUI::productRow(Product* p) {
    string flag = p->getAvailableQty() <= p->getReorderLevel() ? " *" : "";
    return "  " + TextUtil::padRight(p->getSku(), 12) + TextUtil::padRight(p->getName(), 24) + " " +
           TextUtil::padRight(Types::name(p->getType()), 12) +
           TextUtil::padLeft(std::to_string(p->getAvailableQty()), 8) +
           TextUtil::padLeft(std::to_string(p->getReorderLevel()), 9) +
           TextUtil::padLeft(TextUtil::money(p->getUnitPrice()), 11) +
           TextUtil::padLeft(TextUtil::money(p->stockValue()), 14) + flag;
}

void ConsoleUI::printProductTable(const DynamicArray<Product*>& list, bool paged) {
    if (list.isEmpty()) {
        cout << "  (no products)\n";
        return;
    }
    cout << productHeader() << "\n";
    for (int i = 0; i < list.size(); i++) {
        cout << productRow(list[i]) << "\n";
        if (paged && (i + 1) % 20 == 0 && i + 1 < list.size()) {
            string s = Input::line("  -- " + std::to_string(i + 1) + " of " + std::to_string(list.size()) +
                                   " shown. Enter = next page, q = stop: ");
            if (TextUtil::toLower(s) == "q") break;
        }
    }
    cout << "  (" << list.size() << " products; * = at or below reorder level)\n";
}

void ConsoleUI::printProductDetails(Product* p) {
    cout << "\n  SKU        : " << p->getSku() << "\n";
    cout << "  Name       : " << p->getName() << "\n";
    cout << "  Barcode    : " << p->getBarcode() << "\n";
    cout << "  Category   : " << p->getCategory() << "\n";
    cout << "  Type       : " << Types::name(p->getType())
         << (p->usesLifo() ? "  (batches in a LIFO stack)" : "  (batches in a FIFO queue)") << "\n";
    cout << "  Unit/price : " << p->getUnit() << " @ " << TextUtil::money(p->getUnitPrice()) << "\n";
    cout << "  Stock      : " << p->getAvailableQty() << "   (reorder level " << p->getReorderLevel() << ")"
         << (p->getAvailableQty() <= p->getReorderLevel() ? "  LOW" : "") << "\n";
    cout << "  Value      : " << TextUtil::money(p->stockValue()) << "\n";

    DynamicArray<Batch*> batches;
    p->batchesInIssueOrder(batches);
    cout << "\n  Batches in issue order (" << (p->usesLifo() ? "stack top first" : "queue front first") << "):\n";
    if (batches.isEmpty()) {
        cout << "    (none)\n";
        return;
    }
    cout << "    " << TextUtil::padRight("Batch", 10) << TextUtil::padLeft("Qty", 8) << "  "
         << TextUtil::padRight("Received", 12) << TextUtil::padRight("Expiry", 12) << "Bin\n";
    for (int i = 0; i < batches.size(); i++) {
        Batch* b = batches[i];
        cout << "    " << TextUtil::padRight(b->batchId, 10) << TextUtil::padLeft(std::to_string(b->remainingQty), 8)
             << "  " << TextUtil::padRight(b->receivedDate.toString(), 12)
             << TextUtil::padRight(b->hasExpiry() ? b->expiryDate.toString() : "-", 12) << b->binLocation << "\n";
    }
}

// ------------------------------------------------------------ reports

void ConsoleUI::reportMenu() {
    while (true) {
        printHeader("REPORTS (sorted with our own merge sort)");
        cout << "  1. Inventory report (sort by SKU / name / quantity / value)\n";
        cout << "  2. Low-stock report\n";
        cout << "  3. Expiry report (batches expiring within N days)\n";
        cout << "  4. Movement history of a product\n";
        cout << "  5. Stock value by category\n  0. Back\n";
        int choice = Input::integer("Choose an option: ", 0, 5);
        if (choice == 0) return;
        try {
            if (choice == 1) inventoryReport();
            else if (choice == 2) lowStockReport();
            else if (choice == 3) expiryReport();
            else if (choice == 4) movementHistory();
            else categorySummary();
        } catch (const AppError& e) {
            cout << "\n  Error: " << e.what() << "\n";
        }
    }
}

void ConsoleUI::inventoryReport() {
    cout << "  Sort by: 1 = SKU, 2 = name, 3 = quantity, 4 = stock value\n";
    int key = Input::integer("Sort key: ", 1, 4);
    bool desc = Input::yesNo("Descending order?");
    DynamicArray<Product*> list;
    inv.catalog().listAll(list);       // already in SKU order from the AVL tree
    MergeSort<Product*>::CompareFn cmp = nullptr;
    string label;
    if (key == 1) { cmp = desc ? Comparators::bySkuDesc : Comparators::bySku; label = "SKU"; }
    else if (key == 2) { cmp = desc ? Comparators::byNameDesc : Comparators::byName; label = "name"; }
    else if (key == 3) { cmp = desc ? Comparators::byQuantityDesc : Comparators::byQuantity; label = "quantity"; }
    else { cmp = desc ? Comparators::byValueDesc : Comparators::byValue; label = "stock value"; }
    MergeSort<Product*>::sort(list, cmp);

    printHeader("INVENTORY REPORT - sorted by " + label + (desc ? " (descending)" : " (ascending)") + "  " +
                inv.today().toString());
    printProductTable(list, true);
    double total = 0;
    long long units = 0;
    for (int i = 0; i < list.size(); i++) {
        total += list[i]->stockValue();
        units += list[i]->getAvailableQty();
    }
    cout << "  Total units: " << units << "   Total stock value: " << TextUtil::money(total) << "\n";
}

void ConsoleUI::lowStockReport() {
    DynamicArray<Product*> all, low;
    inv.catalog().listAll(all);
    for (int i = 0; i < all.size(); i++)
        if (all[i]->getAvailableQty() <= all[i]->getReorderLevel()) low.add(all[i]);
    MergeSort<Product*>::sort(low, Comparators::byQuantity);
    printHeader("LOW-STOCK REPORT (quantity <= reorder level, lowest first)");
    printProductTable(low, true);
}

void ConsoleUI::expiryReport() {
    int days = Input::integer("Show batches expiring within how many days (0-3650)? ", 0, 3650);
    DynamicArray<Batch*> list;
    inv.expiringWithin(days, list);
    printHeader("EXPIRY REPORT - next " + std::to_string(days) + " day(s) from " + inv.today().toString());
    if (list.isEmpty()) {
        cout << "  No active batch expires in this period.\n";
        return;
    }
    cout << "  " << TextUtil::padRight("Expiry", 12) << TextUtil::padLeft("Days", 5) << "  " << TextUtil::padRight("Batch", 10)
         << TextUtil::padRight("SKU", 13) << TextUtil::padRight("Name", 24) << TextUtil::padLeft("Qty", 7) << "  Bin\n";
    for (int i = 0; i < list.size(); i++) {
        Batch* b = list[i];
        Product* p = inv.findBySku(b->sku);
        cout << "  " << TextUtil::padRight(b->expiryDate.toString(), 12)
             << TextUtil::padLeft(std::to_string(inv.today().daysUntil(b->expiryDate)), 5) << "  "
             << TextUtil::padRight(b->batchId, 10) << TextUtil::padRight(b->sku, 13)
             << TextUtil::padRight(p ? p->getName() : "", 23) << " " << TextUtil::padLeft(std::to_string(b->remainingQty), 7)
             << "  " << b->binLocation << "\n";
        if ((i + 1) % 20 == 0 && i + 1 < list.size()) {
            string s = Input::line("  -- Enter = next page, q = stop: ");
            if (TextUtil::toLower(s) == "q") break;
        }
    }
    cout << "  (" << list.size() << " batches)\n";
}

void ConsoleUI::movementHistory() {
    string code = Input::line("SKU or barcode (blank to cancel): ");
    if (code.empty()) return;
    Product* p = inv.findByCode(code);
    string sku = p ? p->getSku() : TextUtil::toUpper(code);
    DynamicArray<StockMovement*> list;
    inv.log().forSku(sku, 30, list);
    printHeader("MOVEMENT HISTORY OF " + sku + " (newest first, max 30)");
    if (list.isEmpty()) {
        cout << "  No movements recorded.\n";
        return;
    }
    for (int i = 0; i < list.size(); i++) {
        StockMovement* m = list[i];
        cout << "  " << m->movementId << "  " << m->timestamp << "  " << TextUtil::padRight(Types::name(m->type), 17)
             << TextUtil::padLeft(std::to_string(m->totalQty), 7) << "  " << m->note << "\n";
        cout << "            batches:";
        for (int j = 0; j < m->allocations.size(); j++)
            cout << " " << m->allocations[j].batchId << " x" << m->allocations[j].qty;
        cout << "\n";
    }
}

void ConsoleUI::categorySummary() {
    DynamicArray<Product*> list;
    inv.catalog().listAll(list);
    MergeSort<Product*>::sort(list, Comparators::byCategory);   // groups equal categories together
    printHeader("STOCK VALUE BY CATEGORY");
    if (list.isEmpty()) {
        cout << "  (no products)\n";
        return;
    }
    cout << "  " << TextUtil::padRight("Category", 22) << TextUtil::padLeft("Products", 9) << TextUtil::padLeft("Units", 12)
         << TextUtil::padLeft("Value", 16) << "\n";
    double grand = 0;
    int i = 0;
    while (i < list.size()) {
        string cat = list[i]->getCategory();
        int count = 0;
        long long units = 0;
        double value = 0;
        while (i < list.size() && TextUtil::toLower(list[i]->getCategory()) == TextUtil::toLower(cat)) {
            count++;
            units += list[i]->getAvailableQty();
            value += list[i]->stockValue();
            i++;
        }
        grand += value;
        cout << "  " << TextUtil::padRight(cat, 22) << TextUtil::padLeft(std::to_string(count), 9)
             << TextUtil::padLeft(std::to_string(units), 12) << TextUtil::padLeft(TextUtil::money(value), 16) << "\n";
    }
    cout << "  " << TextUtil::padRight("TOTAL", 22) << TextUtil::padLeft(std::to_string(list.size()), 9)
         << TextUtil::padLeft("", 12) << TextUtil::padLeft(TextUtil::money(grand), 16) << "\n";
}

// ------------------------------------------------------------ data and statistics

void ConsoleUI::dataMenu() {
    while (true) {
        printHeader("DATA AND STATISTICS  (data folder: " + folder + ")");
        cout << "  1. Save now\n  2. Reload from the data folder (unsaved changes are lost)\n";
        cout << "  3. Load a dataset from another folder\n  4. Data structure statistics\n  0. Back\n";
        int choice = Input::integer("Choose an option: ", 0, 4);
        if (choice == 0) return;
        if (choice == 1) {
            string error;
            if (inv.save(folder, error)) cout << "  Saved to '" << folder << "'.\n";
            else cout << "  Error: " << error << "\n";
        } else if (choice == 4) {
            statistics();
            Input::pause();
        } else {
            string from = folder;
            if (choice == 3) {
                from = Input::line("Folder that contains products.csv / batches.csv (blank to cancel): ");
                if (from.empty()) continue;
            }
            if (!Inventory::hasDataFiles(from)) {
                cout << "  No products.csv found in '" << from << "'. Nothing was changed.\n";
                continue;
            }
            if (!Input::yesNo("This replaces everything in memory. Continue?")) continue;
            LoadSummary s = inv.load(from);
            cout << "  Loaded " << s.products << " products, " << s.batches << " batches, " << s.movements
                 << " movements, " << s.alerts << " alerts. Skipped rows: " << s.skipped << "\n";
            for (int i = 0; i < s.problems.size(); i++) cout << "    - " << s.problems[i] << "\n";
            int expired = inv.runExpirySweep(nullptr);
            if (expired > 0) cout << "  Expiry sweep: " << expired << " batch(es) had expired and were written off.\n";
            if (choice == 3) {
                folder = from;
                cout << "  From now on data will be saved to '" << folder << "'.\n";
            }
        }
    }
}

void ConsoleUI::statistics() {
    printHeader("DATA STRUCTURE STATISTICS");
    ProductCatalog& c = inv.catalog();
    int n = c.count();
    double limit = 1.44 * std::log2((double)n + 2) - 0.328;
    cout << "  AVL tree (products by SKU)\n";
    cout << "    nodes: " << n << "   height: " << c.treeHeight() << "   AVL height limit 1.44*log2(n+2): "
         << TextUtil::fixed(limit, 1) << "   valid: " << (c.treeIsValid() ? "yes" : "NO") << "\n";
    const HashTable<Product*>& h = c.barcodeTable();
    cout << "  Hash table (barcode -> product, separate chaining)\n";
    cout << "    entries: " << h.size() << "   buckets: " << h.getCapacity() << "   used buckets: " << h.usedBuckets()
         << "   load factor: " << TextUtil::fixed(h.loadFactor(), 3) << "   longest chain: " << h.longestChain()
         << "   resizes: " << h.resizeCount() << "\n";
    cout << "  Min-heap (batches by expiry date)\n";
    cout << "    entries: " << inv.expiry().heapSize() << " (includes used-up batches waiting for lazy removal)"
         << "   heap order valid: " << (inv.expiry().heapIsValid() ? "yes" : "NO") << "\n";
    cout << "  Batches: " << inv.batchCount() << " in total, " << inv.activeBatchCount() << " active (in queues/stacks)\n";
    cout << "  Alert queue: " << inv.alerts().pendingCount() << " pending\n";
    cout << "  Movement log (dynamic array): " << inv.log().size() << " movements\n";

    DynamicArray<Product*> all;
    c.listAll(all);
    int perishable = 0, stacked = 0, general = 0;
    long long units = 0;
    double value = 0;
    for (int i = 0; i < all.size(); i++) {
        if (all[i]->getType() == ProductType::PERISHABLE) perishable++;
        else if (all[i]->getType() == ProductType::STACKED_BIN) stacked++;
        else general++;
        units += all[i]->getAvailableQty();
        value += all[i]->stockValue();
    }
    cout << "  Products by type: PERISHABLE " << perishable << ", STACKED_BIN " << stacked << ", GENERAL " << general
         << "\n";
    cout << "  Units in stock: " << units << "   Stock value: " << TextUtil::money(value) << "\n";
}
