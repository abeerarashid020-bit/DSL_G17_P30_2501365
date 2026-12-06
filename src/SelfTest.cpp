#include "../include/SelfTest.h"
#include <cmath>
#include <iostream>
#include "../include/AVLTree.h"
#include "../include/AppError.h"
#include "../include/Comparators.h"
#include "../include/HashTable.h"
#include "../include/Inventory.h"
#include "../include/LinkedQueue.h"
#include "../include/LinkedStack.h"
#include "../include/MergeSort.h"
#include "../include/MinHeap.h"
#include "../include/TextUtil.h"

using std::cout;
using std::string;

static string allocText(const StockOutResult& r) {
    string s;
    for (int i = 0; i < r.allocations.size(); i++) {
        if (i > 0) s += " + ";
        s += r.allocations[i].batchId + ":" + std::to_string(r.allocations[i].qty);
    }
    return s + " left " + std::to_string(r.remainingAfter);
}

static Date day(int y, int m, int d) { return Date(y, m, d); }

static int compareInt(const int& a, const int& b) { return a < b ? -1 : (a > b ? 1 : 0); }

void SelfTest::check(const string& id, const string& name, const string& expected, const string& actual) {
    bool ok = (expected == actual);
    if (ok) passed++;
    else failed++;
    cout << "  " << TextUtil::padRight(id, 5) << TextUtil::padRight(name, 30) << (ok ? "PASS" : "FAIL") << "\n";
    cout << "        expected: " << expected << "\n";
    cout << "        actual  : " << actual << "\n";
}

bool SelfTest::runAll() {
    cout << "\n================ SELF-TEST SUITE ================\n";
    businessTests();
    structureTests();
    cout << "-------------------------------------------------\n";
    cout << "  " << passed << " passed, " << failed << " failed\n";
    return failed == 0;
}

// ------------------------------------------------------------ scenario tests

void SelfTest::businessTests() {
    Inventory inv;
    inv.setSimulatedDate(day(2026, 11, 10));

    // T1 register and look up by SKU (AVL) and by barcode (hash)
    Product* milk = inv.addProduct("MILK-01", "Fresh Milk 1L", "5901234123457", "Dairy", ProductType::PERISHABLE,
                                   "pcs", 1.20, 30);
    inv.addProduct("BOX-77", "Cardboard Box Large", "4006381333931", "Packaging",
                                  ProductType::STACKED_BIN, "pcs", 2.50, 20);
    Product* med = inv.addProduct("MED-03", "Paracetamol 500mg", "8901030865275", "Pharmacy", ProductType::GENERAL,
                                  "box", 0.90, 40);
    bool same = inv.findBySku("milk-01") == milk && inv.findByBarcode("5901234123457") == milk;
    check("T1", "Register and lookup", "same product by SKU and barcode",
          same ? "same product by SKU and barcode" : "different results");

    // T2 duplicate SKU / barcode are rejected and nothing is half-inserted
    string t2;
    try {
        inv.addProduct("MILK-01", "Copy", "1111111111111", "Dairy", ProductType::GENERAL, "pcs", 1, 1);
        t2 += "SKU accepted; ";
    } catch (const AppError&) {
        t2 += "SKU rejected; ";
    }
    try {
        inv.addProduct("NEW-01", "Copy", "5901234123457", "Dairy", ProductType::GENERAL, "pcs", 1, 1);
        t2 += "barcode accepted; ";
    } catch (const AppError&) {
        t2 += "barcode rejected; ";
    }
    t2 += "count " + std::to_string(inv.catalog().count());
    check("T2", "Duplicate SKU and barcode", "SKU rejected; barcode rejected; count 3", t2);

    // T3 FIFO for a perishable product (queue)
    Batch* b1 = inv.stockIn("MILK-01", 40, day(2026, 11, 12), "A1");
    Batch* b2 = inv.stockIn("MILK-01", 50, day(2026, 11, 20), "A2");
    string rootBefore = inv.nextToExpire()->batchId;
    StockOutResult r3 = inv.stockOut("MILK-01", 60, "T3");
    check("T3", "FIFO stock out (queue)", b1->batchId + ":40 + " + b2->batchId + ":20 left 30", allocText(r3));

    // T4 LIFO for a stacked bin (stack)
    Batch* b3 = inv.stockIn("BOX-77", 60, Date(), "S1");
    Batch* b4 = inv.stockIn("BOX-77", 20, Date(), "S1");
    StockOutResult r4 = inv.stockOut("BOX-77", 30, "T4");
    check("T4", "LIFO stock out (stack)", b4->batchId + ":20 + " + b3->batchId + ":10 left 50", allocText(r4));

    // T5 the heap root is always the next batch to expire
    string rootAfter = inv.nextToExpire()->batchId;
    check("T5", "Min-heap next to expire", b1->batchId + " then " + b2->batchId, rootBefore + " then " + rootAfter);

    // T6 strict atomic stock out (MILK-01 has 30 left)
    string t7;
    try {
        inv.stockOut("MILK-01", 100, "T7");
        t7 = "issued";
    } catch (const AppError&) {
        t7 = "rejected";
    }
    t7 += ", stock " + std::to_string(milk->getAvailableQty()) + ", batch " + std::to_string(b2->remainingQty);
    check("T6", "Atomic insufficient stock", "rejected, stock 30, batch 30", t7);

    // T7 expiry sweep writes off the expired batch and queues an EXPIRED alert
    int alertsBefore = inv.alerts().pendingCount();
    inv.setSimulatedDate(day(2026, 11, 21));
    DynamicArray<Batch*> written;
    int n = inv.runExpirySweep(&written);
    string t6 = std::to_string(n) + " written off, status " + Types::name(b2->status) + ", stock " +
                std::to_string(milk->getAvailableQty()) + ", new alerts " +
                std::to_string(inv.alerts().pendingCount() - alertsBefore);
    check("T7", "Expiry sweep", "1 written off, status EXPIRED, stock 0, new alerts 2", t6);

    // T8 low stock alert (reorder level 40)
    inv.stockIn("MED-03", 45, Date(), "M1");
    int before8 = inv.alerts().pendingCount();
    inv.stockOut("MED-03", 10, "T8");
    check("T8", "Low-stock alert", "1 new LOW_STOCK alert",
          std::to_string(inv.alerts().pendingCount() - before8) + " new " +
              (med->getAlertLevel() == 1 ? "LOW_STOCK alert" : "?"));

    // T9 no duplicate alert while still low
    int before10 = inv.alerts().pendingCount();
    inv.stockOut("MED-03", 5, "T10");
    check("T9", "No duplicate low alert", "0 new alerts",
          std::to_string(inv.alerts().pendingCount() - before10) + " new alerts");

    // T10 alert re-arms after stock goes back above the reorder level
    inv.stockIn("MED-03", 40, Date(), "M1");                // 30 + 40 = 70
    int before11 = inv.alerts().pendingCount();
    inv.stockOut("MED-03", 35, "T11");                      // 35 -> low again
    check("T10", "Low alert re-arms", "1 new alert, stock 35",
          std::to_string(inv.alerts().pendingCount() - before11) + " new alert, stock " +
              std::to_string(med->getAvailableQty()));

    // T11 out of stock alert
    int before12 = inv.alerts().pendingCount();
    inv.stockOut("MED-03", 35, "T12");
    Alert last;
    DynamicArray<Alert> pending;
    inv.alerts().pendingList(pending);
    last = pending[pending.size() - 1];
    check("T11", "Out-of-stock alert", "1 new OUT_OF_STOCK, stock 0",
          std::to_string(inv.alerts().pendingCount() - before12) + " new " + Types::name(last.type) + ", stock " +
              std::to_string(med->getAvailableQty()));

    // T12 expired stock is never issued
    inv.setSimulatedDate(day(2026, 12, 1));
    Batch* y1 = inv.stockIn("MILK-01", 50, day(2026, 12, 3), "A3");
    inv.stockIn("MILK-01", 30, day(2026, 12, 20), "A4");
    inv.setSimulatedDate(day(2026, 12, 4));                  // y1 has now expired
    string t13;
    try {
        inv.stockOut("MILK-01", 60, "T13");
        t13 = "issued";
    } catch (const AppError&) {
        t13 = "rejected";
    }
    t13 += ", " + y1->batchId + " " + Types::name(y1->status) + ", stock " + std::to_string(milk->getAvailableQty());
    check("T12", "Expired stock never issued", "rejected, " + y1->batchId + " EXPIRED, stock 30", t13);

    // T13 sorted report: quantity descending with our merge sort
    DynamicArray<Product*> list;
    inv.catalog().listAll(list);
    MergeSort<Product*>::sort(list, Comparators::byQuantityDesc);
    string order;
    for (int i = 0; i < list.size(); i++) order += (i ? " " : "") + list[i]->getSku() + "=" + std::to_string(list[i]->getAvailableQty());
    check("T13", "Merge sort by quantity desc", "BOX-77=50 MILK-01=30 MED-03=0", order);

    // T14 merge sort is stable: name order kept inside each category
    Inventory s;
    s.addProduct("P-1", "Banana", "10000001", "Fruit", ProductType::GENERAL, "kg", 1, 0);
    s.addProduct("P-2", "Apple", "10000002", "Fruit", ProductType::GENERAL, "kg", 1, 0);
    s.addProduct("P-3", "Carrot", "10000003", "Veg", ProductType::GENERAL, "kg", 1, 0);
    s.addProduct("P-4", "Bean", "10000004", "Veg", ProductType::GENERAL, "kg", 1, 0);
    DynamicArray<Product*> fruit;
    s.catalog().listAll(fruit);
    MergeSort<Product*>::sort(fruit, Comparators::byName);
    MergeSort<Product*>::sort(fruit, Comparators::byCategory);
    string t14;
    for (int i = 0; i < fruit.size(); i++) t14 += (i ? " " : "") + fruit[i]->getName();
    check("T14", "Merge sort stability", "Apple Banana Bean Carrot", t14);

    // T15 save and load round trip (test files are named selftest_*.csv so
    // the real data files are never overwritten)
    string error;
    string t15;
    if (!inv.save(folder, error, "selftest_")) {
        t15 = "could not save: " + error;
    } else {
        Inventory copy;
        LoadSummary ls = copy.load(folder, "selftest_");
        Product* m = copy.findBySku("MILK-01");
        Product* b = copy.findBySku("BOX-77");
        Batch* nextBox = b ? b->peekNextBatch() : nullptr;
        t15 = std::to_string(ls.products) + " products, MILK-01 " + std::to_string(m ? m->getAvailableQty() : -1) +
              ", BOX-77 top " + (nextBox ? nextBox->batchId : string("none")) + ", skipped " +
              std::to_string(ls.skipped);
    }
    check("T15", "Save / load round trip", "3 products, MILK-01 30, BOX-77 top " + b3->batchId + ", skipped 0", t15);
}

// ------------------------------------------------------------ data structure tests

void SelfTest::structureTests() {
    // T16 AVL: 1000 keys inserted in sorted order (worst case for a plain BST)
    AVLTree<int, int> tree;
    for (int i = 1; i <= 1000; i++) tree.insert(i, i * 10);
    int h = tree.height();
    bool bounded = h <= (int)(1.44 * std::log2(1002.0));
    check("T16", "AVL 1000 sorted inserts", "valid, height <= 14", string(tree.isValid() ? "valid" : "INVALID") +
          ", height " + (bounded ? "<= 14" : std::to_string(h)));

    // T17 AVL: delete the ROOT 500 times (hardest delete: two children)
    bool ok = true;
    for (int i = 0; i < 500; i++) {
        int key = *tree.rootKey();
        if (!tree.remove(key) || tree.search(key) != nullptr || !tree.isValid()) ok = false;
    }
    AVLTree<int, int> one;
    one.insert(7, 70);
    bool single = one.remove(7) && one.isEmpty() && !one.remove(7) && one.search(7) == nullptr;
    check("T17", "AVL root deletes/single node", "500 root deletes valid, size 500, single ok",
          string(ok ? "500 root deletes valid" : "delete FAILED") + ", size " + std::to_string(tree.size()) +
              (single ? ", single ok" : ", single FAILED"));

    // T18 hash table: 5000 keys force resizing; all keys still found
    HashTable<int> table;
    for (int i = 0; i < 5000; i++) table.put("890" + std::to_string(1000000 + i), i);
    bool allFound = true;
    for (int i = 0; i < 5000; i++) {
        int* v = table.get("890" + std::to_string(1000000 + i));
        if (v == nullptr || *v != i) allFound = false;
    }
    bool removed = table.remove("8901002500") && !table.contains("8901002500") && table.size() == 4999;
    check("T18", "Hash table resize + remove", "all found, resized, load <= 0.75, remove ok",
          string(allFound ? "all found" : "MISSING keys") + (table.resizeCount() > 0 ? ", resized" : ", no resize") +
              (table.loadFactor() <= 0.75 ? ", load <= 0.75" : ", load too high") +
              (removed ? ", remove ok" : ", remove FAILED"));

    // T19 min-heap: 1000 pseudo-random numbers come out in ascending order
    MinHeap<int> heap(compareInt);
    unsigned int seed = 12345;
    for (int i = 0; i < 1000; i++) {
        seed = seed * 1103515245u + 12345u;
        heap.insert((int)((seed / 65536u) % 100000u));
    }
    bool sorted = heap.isValidHeap();
    int prev = -1;
    while (!heap.isEmpty()) {
        int x = heap.extractMin();
        if (x < prev) sorted = false;
        prev = x;
    }
    bool emptyThrows = false;
    try {
        heap.extractMin();
    } catch (const AppError&) {
        emptyThrows = true;
    }
    check("T19", "Min-heap order + empty", "ascending, empty throws",
          string(sorted ? "ascending" : "NOT sorted") + (emptyThrows ? ", empty throws" : ", no error on empty"));

    // T20 queue and stack order and empty behaviour
    LinkedQueue<int> q;
    LinkedStack<int> st;
    for (int i = 1; i <= 3; i++) {
        q.enqueue(i);
        st.push(i);
    }
    string order;
    for (int i = 0; i < 3; i++) order += std::to_string(q.dequeue());   // one call per statement:
    order += "/";                                                        // the order of evaluation
    for (int i = 0; i < 3; i++) order += std::to_string(st.pop());      // inside one + chain is not fixed
    int errors = 0;
    try { q.dequeue(); } catch (const AppError&) { errors++; }
    try { st.pop(); } catch (const AppError&) { errors++; }
    q.enqueue(9);    // queue must work again after becoming empty (tail reset)
    order += (q.peek() == 9 && q.size() == 1) ? ", reuse ok" : ", reuse FAILED";
    check("T20", "Queue FIFO / stack LIFO", "123/321, reuse ok, 2 empty errors",
          order + ", " + std::to_string(errors) + " empty errors");
}
