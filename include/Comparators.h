#ifndef COMPARATORS_H
#define COMPARATORS_H

#include "Product.h"
#include "TextUtil.h"

// Compare functions for MergeSort: return <0 if a comes first, >0 if b comes
// first, 0 if equal. The "Desc" versions just swap the arguments.
class Comparators {
public:
    static int bySku(Product* const& a, Product* const& b) { return compareText(a->getSku(), b->getSku()); }

    static int byName(Product* const& a, Product* const& b) {
        return compareText(TextUtil::toLower(a->getName()), TextUtil::toLower(b->getName()));
    }

    static int byCategory(Product* const& a, Product* const& b) {
        return compareText(TextUtil::toLower(a->getCategory()), TextUtil::toLower(b->getCategory()));
    }

    static int byQuantity(Product* const& a, Product* const& b) {
        return compareNumber(a->getAvailableQty(), b->getAvailableQty());
    }

    static int byValue(Product* const& a, Product* const& b) {
        return compareNumber(a->stockValue(), b->stockValue());
    }

    static int bySkuDesc(Product* const& a, Product* const& b) { return bySku(b, a); }
    static int byNameDesc(Product* const& a, Product* const& b) { return byName(b, a); }
    static int byQuantityDesc(Product* const& a, Product* const& b) { return byQuantity(b, a); }
    static int byValueDesc(Product* const& a, Product* const& b) { return byValue(b, a); }

private:
    static int compareText(const std::string& a, const std::string& b) {
        if (a == b) return 0;
        return a < b ? -1 : 1;
    }

    static int compareNumber(double a, double b) {
        if (a == b) return 0;
        return a < b ? -1 : 1;
    }
};

#endif
