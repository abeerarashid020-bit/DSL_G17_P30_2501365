#ifndef CONSOLE_UI_H
#define CONSOLE_UI_H

#include <string>
#include "Inventory.h"

// Menu-driven console interface. It only reads input, calls Inventory and
// prints results; all business rules live in Inventory.
class ConsoleUI {
public:
    ConsoleUI(Inventory& inventory, const std::string& dataFolder);
    void run();
    void saveOnExit();

private:
    Inventory& inv;
    std::string folder;

    void printHeader(const std::string& title) const;
    void mainMenuHeader();

    // ConsoleUI.cpp
    void productMenu();
    void addProduct();
    void editProduct();
    void removeProduct();
    void viewProduct();
    void listProducts();
    void stockIn();
    void stockOut();
    void barcodeLookup();
    void skuSearch();
    void nextToExpire();
    void expirySweep();
    void alertMenu();
    void settingsMenu();
    Product* askProduct(const std::string& prompt);   // SKU or barcode, blank = cancel

    // Reports.cpp
    void reportMenu();
    void inventoryReport();
    void lowStockReport();
    void expiryReport();
    void movementHistory();
    void categorySummary();
    void dataMenu();
    void statistics();
    void printProductDetails(Product* p);
    void printProductTable(const DynamicArray<Product*>& list, bool paged);
    static std::string productRow(Product* p);
    static std::string productHeader();
};

#endif
