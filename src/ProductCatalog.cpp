#include "../include/ProductCatalog.h"
#include "../include/AppError.h"

ProductCatalog::~ProductCatalog() { clear(); }

void ProductCatalog::add(Product* product) {
    if (bySku.search(product->getSku()) != nullptr)
        throw AppError("SKU " + product->getSku() + " already exists");
    if (byBarcode.get(product->getBarcode()) != nullptr)
        throw AppError("Barcode " + product->getBarcode() + " already belongs to another product");
    bySku.insert(product->getSku(), product);          // O(log n)
    byBarcode.put(product->getBarcode(), product);      // O(1) average
}

bool ProductCatalog::remove(const std::string& sku) {
    Product** found = bySku.search(sku);
    if (found == nullptr) return false;
    Product* product = *found;
    byBarcode.remove(product->getBarcode());
    bySku.remove(sku);
    delete product;
    return true;
}

Product* ProductCatalog::findBySku(const std::string& sku) {
    Product** found = bySku.search(sku);
    return found == nullptr ? nullptr : *found;
}

Product* ProductCatalog::findByBarcode(const std::string& barcode) {
    Product** found = byBarcode.get(barcode);
    return found == nullptr ? nullptr : *found;
}

void ProductCatalog::listAll(DynamicArray<Product*>& out) const {
    bySku.inorder(out);
}

void ProductCatalog::clear() {
    DynamicArray<Product*> all;
    bySku.inorder(all);
    for (int i = 0; i < all.size(); i++) delete all[i];
    bySku.clear();
    byBarcode.clear();
}
