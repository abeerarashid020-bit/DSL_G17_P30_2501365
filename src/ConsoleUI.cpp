#include "../include/ConsoleUI.h"
#include <iostream>
#include "../include/AppError.h"
#include "../include/Input.h"
#include "../include/SelfTest.h"
#include "../include/TextUtil.h"

using std::cout;
using std::string;

ConsoleUI::ConsoleUI(Inventory& inventory, const string& dataFolder) : inv(inventory), folder(dataFolder) {}

void ConsoleUI::printHeader(const string& title) const {
    cout << "\n------------------------------------------------------------\n";
    cout << " " << title << "\n";
    cout << "------------------------------------------------------------\n";
}

void ConsoleUI::mainMenuHeader() {
    cout << "\n============================================================\n";
    cout << "   WAREHOUSE INVENTORY WITH EXPIRY TRACKING\n";
    cout << "   Date: " << inv.today().toString() << (inv.usingSimulatedDate() ? " (working date)" : " (system date)")
         << "   Products: " << inv.catalog().count() << "   Alerts: " << inv.alerts().pendingCount() << "\n";
    cout << "============================================================\n";
}

void ConsoleUI::run() {
    while (true) {
        mainMenuHeader();
        cout << "  1. Product management\n";
        cout << "  2. Stock in  (receive a batch)\n";
        cout << "  3. Stock out (issue goods: FIFO / LIFO)\n";
        cout << "  4. Barcode lookup            [hash table]\n";
        cout << "  5. Search product by SKU     [AVL tree]\n";
        cout << "  6. Next batch to expire      [min-heap]\n";
        cout << "  7. Run expiry sweep\n";
        cout << "  8. Alerts                    [queue]\n";
        cout << "  9. Reports                   [merge sort]\n";
        cout << " 10. Data and statistics (save / load)\n";
        cout << " 11. Settings (working date)\n";
        cout << " 12. Run self-tests\n";
        cout << "  0. Save and exit\n";
        int choice = Input::integer("Choose an option: ", 0, 12);
        try {
            switch (choice) {
                case 1: productMenu(); break;
                case 2: stockIn(); break;
                case 3: stockOut(); break;
                case 4: barcodeLookup(); break;
                case 5: skuSearch(); break;
                case 6: nextToExpire(); break;
                case 7: expirySweep(); break;
                case 8: alertMenu(); break;
                case 9: reportMenu(); break;
                case 10: dataMenu(); break;
                case 11: settingsMenu(); break;
                case 12: {
                    SelfTest tests(folder);
                    tests.runAll();
                    Input::pause();
                    break;
                }
                case 0: saveOnExit(); return;
            }
        } catch (const AppError& e) {
            cout << "\n  Error: " << e.what() << "\n";
        }
    }
}

void ConsoleUI::saveOnExit() {
    string error;
    if (inv.save(folder, error)) cout << "\nAll data saved to '" << folder << "'. Goodbye!\n";
    else cout << "\nWARNING: " << error << "\n";
}

Product* ConsoleUI::askProduct(const string& prompt) {
    while (true) {
        string code = Input::line(prompt);
        if (code.empty()) return nullptr;                 // blank = go back
        Product* p = inv.findByCode(code);
        if (p != nullptr) return p;
        cout << "  No product found with SKU or barcode '" << code << "'. Try again or press Enter to go back.\n";
    }
}

// ------------------------------------------------------------ products

void ConsoleUI::productMenu() {
    while (true) {
        printHeader("PRODUCT MANAGEMENT");
        cout << "  1. Add product\n  2. Edit product\n  3. Remove product\n";
        cout << "  4. View product details and batches\n  5. List all products (sorted by SKU)\n  0. Back\n";
        int choice = Input::integer("Choose an option: ", 0, 5);
        if (choice == 0) return;
        try {
            if (choice == 1) addProduct();
            else if (choice == 2) editProduct();
            else if (choice == 3) removeProduct();
            else if (choice == 4) viewProduct();
            else listProducts();
        } catch (const AppError& e) {
            cout << "\n  Error: " << e.what() << "\n";
        }
    }
}

void ConsoleUI::addProduct() {
    printHeader("ADD PRODUCT");
    string sku;
    while (true) {
        sku = Input::line("SKU (letters/digits/-, e.g. MILK-01), blank to cancel: ");
        if (sku.empty()) return;
        try {
            sku = Inventory::normaliseSku(sku);
            if (inv.findBySku(sku) != nullptr) cout << "  SKU " << sku << " already exists.\n";
            else break;
        } catch (const AppError& e) {
            cout << "  " << e.what() << "\n";
        }
    }
    string barcode;
    while (true) {
        barcode = Input::line("Barcode (8-14 digits): ");
        try {
            Inventory::validateBarcode(barcode);
            if (inv.findByBarcode(barcode) != nullptr) cout << "  That barcode already belongs to another product.\n";
            else break;
        } catch (const AppError& e) {
            cout << "  " << e.what() << "\n";
        }
    }
    string name = Input::text("Name: ", false, 40);
    string category = Input::text("Category: ", false, 20);
    cout << "Type: 1 = PERISHABLE (FIFO queue, expiry required)\n";
    cout << "      2 = STACKED_BIN (LIFO stack)\n";
    cout << "      3 = GENERAL (FIFO queue)\n";
    int t = Input::integer("Choose type: ", 1, 3);
    ProductType type = (t == 1) ? ProductType::PERISHABLE : (t == 2) ? ProductType::STACKED_BIN : ProductType::GENERAL;
    string unit = Input::text("Unit (pcs, kg, box...): ", false, 10);
    double price = Input::decimal("Unit price: ", 0, 10000000);
    int reorder = Input::integer("Reorder level (low-stock alert at or below): ", 0, 1000000);

    Product* p = inv.addProduct(sku, name, barcode, category, type, unit, price, reorder);
    cout << "\n  Product " << p->getSku() << " added (AVL tree and hash table updated).\n";
}

void ConsoleUI::editProduct() {
    printHeader("EDIT PRODUCT");
    Product* p = askProduct("SKU or barcode of the product (blank to cancel): ");
    if (p == nullptr) return;
    cout << "Press Enter to keep the current value.\n";
    string name = Input::text("Name [" + p->getName() + "]: ", true, 40);
    string category = Input::text("Category [" + p->getCategory() + "]: ", true, 20);
    string unit = Input::text("Unit [" + p->getUnit() + "]: ", true, 10);

    double price = p->getUnitPrice();
    while (true) {
        string s = Input::line("Unit price [" + TextUtil::money(price) + "]: ");
        if (s.empty()) break;
        double v = 0;
        if (TextUtil::parseDouble(s, v) && v >= 0 && v <= 10000000) {
            price = v;
            break;
        }
        cout << "  Please enter a price from 0 to 10000000.\n";
    }
    int reorder = p->getReorderLevel();
    while (true) {
        string s = Input::line("Reorder level [" + std::to_string(reorder) + "]: ");
        if (s.empty()) break;
        int v = 0;
        if (TextUtil::parseInt(s, v) && v >= 0 && v <= 1000000) {
            reorder = v;
            break;
        }
        cout << "  Please enter a whole number from 0 to 1000000.\n";
    }
    inv.updateProduct(p, name.empty() ? p->getName() : name, category.empty() ? p->getCategory() : category,
                      unit.empty() ? p->getUnit() : unit, price, reorder);
    cout << "\n  Product " << p->getSku() << " updated. (SKU, barcode and type cannot be changed.)\n";
}

void ConsoleUI::removeProduct() {
    printHeader("REMOVE PRODUCT");
    Product* p = askProduct("SKU or barcode of the product (blank to cancel): ");
    if (p == nullptr) return;
    cout << "  " << p->getSku() << "  " << p->getName() << "  (stock: " << p->getAvailableQty() << ")\n";
    if (p->getAvailableQty() > 0) cout << "  Warning: its remaining stock will be discarded.\n";
    if (!Input::yesNo("Remove this product?")) {
        cout << "  Cancelled.\n";
        return;
    }
    string sku = p->getSku();
    inv.removeProduct(sku);
    cout << "  Product " << sku << " removed from the AVL tree and the hash table.\n";
}

void ConsoleUI::viewProduct() {
    printHeader("PRODUCT DETAILS");
    Product* p = askProduct("SKU or barcode (blank to cancel): ");
    if (p == nullptr) return;
    printProductDetails(p);
    Input::pause();
}

void ConsoleUI::listProducts() {
    printHeader("ALL PRODUCTS (AVL in-order traversal = SKU order)");
    DynamicArray<Product*> list;
    inv.catalog().listAll(list);
    printProductTable(list, true);
}

// ------------------------------------------------------------ stock

void ConsoleUI::stockIn() {
    printHeader("STOCK IN");
    Product* p = askProduct("SKU or barcode (blank to cancel): ");
    if (p == nullptr) return;
    cout << "  " << p->getSku() << "  " << p->getName() << "  [" << Types::name(p->getType()) << "]  stock: "
         << p->getAvailableQty() << " " << p->getUnit() << "\n";
    int qty = Input::integer("Quantity received: ", 1, 1000000);
    bool required = (p->getType() == ProductType::PERISHABLE);
    Date expiry;
    while (true) {
        expiry = Input::date(required ? "Expiry date (YYYY-MM-DD): " : "Expiry date (YYYY-MM-DD, blank = none): ",
                             !required);
        if (expiry.isSet() && expiry < inv.today())
            cout << "  That date is before today (" << inv.today().toString() << "). Enter a later date.\n";
        else break;
    }
    string bin = Input::text("Bin location (blank = none): ", true, 15);
    Batch* b = inv.stockIn(p->getSku(), qty, expiry, bin);
    cout << "\n  Batch " << b->batchId << " received: " << qty << " " << p->getUnit();
    cout << (p->usesLifo() ? " (pushed on the LIFO stack)" : " (added to the back of the FIFO queue)") << "\n";
    if (b->hasExpiry()) cout << "  Expires " << b->expiryDate.toString() << " - added to the expiry min-heap.\n";
    cout << "  New stock level: " << p->getAvailableQty() << "\n";
}

void ConsoleUI::stockOut() {
    printHeader("STOCK OUT");
    Product* p = askProduct("SKU or barcode (blank to cancel): ");
    if (p == nullptr) return;
    cout << "  " << p->getSku() << "  " << p->getName() << "  [" << Types::name(p->getType()) << " -> "
         << (p->usesLifo() ? "LIFO stack" : "FIFO queue") << "]  available: " << p->getAvailableQty() << "\n";
    if (p->getAvailableQty() == 0) {
        cout << "  This product has no stock to issue.\n";
        return;
    }
    int qty = Input::integer("Quantity to issue: ", 1, 1000000);
    if (qty > p->getAvailableQty()) {
        cout << "  Not enough stock: only " << p->getAvailableQty() << " available. Nothing was issued.\n";
        return;
    }
    string note = Input::text("Reason / order no. (blank = Issued): ", true, 30);
    int alertsBefore = inv.alerts().pendingCount();
    StockOutResult r = inv.stockOut(p->getSku(), qty, note);
    cout << "\n  Issued " << r.requested << " " << p->getUnit() << " of " << r.sku << " from:\n";
    for (int i = 0; i < r.allocations.size(); i++)
        cout << "    " << r.allocations[i].batchId << "  x " << r.allocations[i].qty << "\n";
    cout << "  Remaining stock: " << r.remainingAfter << "\n";
    if (inv.alerts().pendingCount() > alertsBefore)
        cout << "  ** New alert queued - see menu 8. **\n";
}

void ConsoleUI::barcodeLookup() {
    printHeader("BARCODE LOOKUP (hash table)");
    string code = Input::line("Scan or type the barcode (blank to cancel): ");
    if (code.empty()) return;
    Product* p = inv.findByBarcode(code);
    if (p == nullptr) {
        cout << "  No product has barcode '" << code << "'.\n";
        return;
    }
    cout << "  Found in bucket " << inv.catalog().barcodeTable().bucketOf(code) << " of "
         << inv.catalog().barcodeTable().getCapacity() << "\n";
    printProductDetails(p);
    Input::pause();
}

void ConsoleUI::skuSearch() {
    printHeader("SEARCH BY SKU (AVL tree)");
    string sku = Input::line("SKU (blank to cancel): ");
    if (sku.empty()) return;
    Product* p = inv.findBySku(sku);
    if (p == nullptr) {
        cout << "  No product has SKU '" << TextUtil::toUpper(sku) << "'.\n";
        return;
    }
    printProductDetails(p);
    Input::pause();
}

// ------------------------------------------------------------ expiry

void ConsoleUI::nextToExpire() {
    printHeader("NEXT BATCH TO EXPIRE (min-heap root)");
    Batch* b = inv.nextToExpire();
    if (b == nullptr) {
        cout << "  No active batch with an expiry date.\n";
        return;
    }
    Product* p = inv.findBySku(b->sku);
    int days = inv.today().daysUntil(b->expiryDate);
    cout << "  Batch    : " << b->batchId << "\n";
    cout << "  Product  : " << b->sku << "  " << (p ? p->getName() : "") << "\n";
    cout << "  Quantity : " << b->remainingQty << "\n";
    cout << "  Bin      : " << b->binLocation << "\n";
    cout << "  Expires  : " << b->expiryDate.toString()
         << (days == 0 ? "  (TODAY)" : "  (in " + std::to_string(days) + " day" + (days == 1 ? "" : "s") + ")") << "\n";

    DynamicArray<Batch*> next;
    inv.upcomingExpiries(10, next);
    cout << "\n  The next " << next.size() << " batches to expire:\n";
    cout << "  " << TextUtil::padRight("Batch", 10) << TextUtil::padRight("SKU", 13) << TextUtil::padLeft("Qty", 7)
         << "  " << TextUtil::padRight("Expiry", 12) << "Days\n";
    for (int i = 0; i < next.size(); i++) {
        cout << "  " << TextUtil::padRight(next[i]->batchId, 10) << TextUtil::padRight(next[i]->sku, 13)
             << TextUtil::padLeft(std::to_string(next[i]->remainingQty), 7) << "  "
             << TextUtil::padRight(next[i]->expiryDate.toString(), 12) << inv.today().daysUntil(next[i]->expiryDate)
             << "\n";
    }
}

void ConsoleUI::expirySweep() {
    printHeader("EXPIRY SWEEP");
    DynamicArray<Batch*> written;
    int n = inv.runExpirySweep(&written);
    if (n == 0) {
        cout << "  No expired batches. Everything in stock is still in date (" << inv.today().toString() << ").\n";
        return;
    }
    cout << "  " << written.size() << " expired batch(es) written off:\n";
    for (int i = 0; i < written.size(); i++)
        cout << "    " << written[i]->batchId << "  " << TextUtil::padRight(written[i]->sku, 13) << " expired "
             << written[i]->expiryDate.toString() << "\n";
    cout << "  EXPIRED alerts were added to the alert queue.\n";
}

// ------------------------------------------------------------ alerts

void ConsoleUI::alertMenu() {
    while (true) {
        printHeader("ALERTS (FIFO queue, oldest first)  -  pending: " + std::to_string(inv.alerts().pendingCount()));
        cout << "  1. View pending alerts\n  2. Acknowledge the oldest alert\n  3. Acknowledge all alerts\n  0. Back\n";
        int choice = Input::integer("Choose an option: ", 0, 3);
        if (choice == 0) return;
        if (choice == 1) {
            DynamicArray<Alert> list;
            inv.alerts().pendingList(list);
            if (list.isEmpty()) cout << "  No pending alerts.\n";
            int shown = 0;
            for (int i = 0; i < list.size(); i++) {
                cout << "  " << list[i].alertId << "  " << TextUtil::padRight(Types::name(list[i].type), 13)
                     << list[i].createdAt << "  " << list[i].message << "\n";
                if (++shown % 20 == 0 && i + 1 < list.size()) {
                    string s = Input::line("  -- Enter for more, q to stop: ");
                    if (TextUtil::toLower(s) == "q") break;
                }
            }
        } else if (choice == 2) {
            Alert a;
            if (inv.alerts().acknowledgeOldest(a)) cout << "  Acknowledged: " << a.alertId << "  " << a.message << "\n";
            else cout << "  No pending alerts.\n";
        } else {
            cout << "  " << inv.alerts().acknowledgeAll() << " alert(s) acknowledged.\n";
        }
    }
}

// ------------------------------------------------------------ settings

void ConsoleUI::settingsMenu() {
    while (true) {
        printHeader("SETTINGS - working date: " + inv.today().toString() +
                    (inv.usingSimulatedDate() ? " (set manually)" : " (system clock)"));
        cout << "  1. Set working date (to demonstrate expiry)\n";
        cout << "  2. Move working date forward by N days\n";
        cout << "  3. Use the system date again\n  0. Back\n";
        int choice = Input::integer("Choose an option: ", 0, 3);
        if (choice == 0) return;
        if (choice == 1) {
            Date d = Input::date("New working date (YYYY-MM-DD): ", false);
            inv.setSimulatedDate(d);
        } else if (choice == 2) {
            int n = Input::integer("Days to move forward (1-3650): ", 1, 3650);
            inv.setSimulatedDate(inv.today().addDays(n));
        } else {
            inv.useSystemDate();
        }
        cout << "  Working date is now " << inv.today().toString() << ".\n";
        cout << "  Batches that expired before this date are written off by the expiry sweep\n";
        cout << "  (menu 7), which also runs automatically before every stock in / stock out.\n";
    }
}
