#ifndef PRODUCT_CATALOG_H
#define PRODUCT_CATALOG_H

#include <string>
#include "AVLTree.h"
#include "DynamicArray.h"
#include "HashTable.h"
#include "Product.h"

// Keeps the two product indexes in step:
//   bySku     : AVL tree   SKU     -> Product*   (sorted, O(log n) search)
//   byBarcode : hash table barcode -> Product*   (O(1) average lookup)
// Both point to the SAME Product object. The catalog owns the products and
// deletes them in its destructor / remove().
class ProductCatalog {
public:
    ProductCatalog() {}
    ~ProductCatalog();

    ProductCatalog(const ProductCatalog&) = delete;
    ProductCatalog& operator=(const ProductCatalog&) = delete;

    void add(Product* product);                         // throws AppError on duplicate SKU / barcode
    bool remove(const std::string& sku);                // deletes the product
    Product* findBySku(const std::string& sku);
    Product* findByBarcode(const std::string& barcode);
    void listAll(DynamicArray<Product*>& out) const;    // ascending SKU order
    int count() const { return bySku.size(); }
    void clear();

    // statistics for the menu and the tests
    int treeHeight() const { return bySku.height(); }
    bool treeIsValid() const { return bySku.isValid(); }
    const HashTable<Product*>& barcodeTable() const { return byBarcode; }

private:
    AVLTree<std::string, Product*> bySku;
    HashTable<Product*> byBarcode;
};

#endif
