#ifndef TYPES_H
#define TYPES_H

#include <string>

// PERISHABLE  -> batches kept in a queue (FIFO), expiry date required
// STACKED_BIN -> batches kept in a stack (LIFO), newest on top
// GENERAL     -> batches kept in a queue (FIFO), expiry optional
enum class ProductType { PERISHABLE, STACKED_BIN, GENERAL };
enum class BatchStatus { ACTIVE, DEPLETED, EXPIRED, DISCARDED };
enum class MovementType { STOCK_IN, STOCK_OUT, EXPIRY_WRITE_OFF };
enum class AlertType { LOW_STOCK, OUT_OF_STOCK, EXPIRED };

class Types {
public:
    static std::string name(ProductType t) {
        if (t == ProductType::PERISHABLE) return "PERISHABLE";
        if (t == ProductType::STACKED_BIN) return "STACKED_BIN";
        return "GENERAL";
    }
    static std::string name(BatchStatus s) {
        if (s == BatchStatus::ACTIVE) return "ACTIVE";
        if (s == BatchStatus::DEPLETED) return "DEPLETED";
        if (s == BatchStatus::EXPIRED) return "EXPIRED";
        return "DISCARDED";
    }
    static std::string name(MovementType t) {
        if (t == MovementType::STOCK_IN) return "STOCK_IN";
        if (t == MovementType::STOCK_OUT) return "STOCK_OUT";
        return "EXPIRY_WRITE_OFF";
    }
    static std::string name(AlertType t) {
        if (t == AlertType::LOW_STOCK) return "LOW_STOCK";
        if (t == AlertType::OUT_OF_STOCK) return "OUT_OF_STOCK";
        return "EXPIRED";
    }

    // Parsers used when loading files; they return false for unknown text.
    static bool parse(const std::string& s, ProductType& out) {
        if (s == "PERISHABLE") out = ProductType::PERISHABLE;
        else if (s == "STACKED_BIN") out = ProductType::STACKED_BIN;
        else if (s == "GENERAL") out = ProductType::GENERAL;
        else return false;
        return true;
    }
    static bool parse(const std::string& s, BatchStatus& out) {
        if (s == "ACTIVE") out = BatchStatus::ACTIVE;
        else if (s == "DEPLETED") out = BatchStatus::DEPLETED;
        else if (s == "EXPIRED") out = BatchStatus::EXPIRED;
        else if (s == "DISCARDED") out = BatchStatus::DISCARDED;
        else return false;
        return true;
    }
    static bool parse(const std::string& s, MovementType& out) {
        if (s == "STOCK_IN") out = MovementType::STOCK_IN;
        else if (s == "STOCK_OUT") out = MovementType::STOCK_OUT;
        else if (s == "EXPIRY_WRITE_OFF") out = MovementType::EXPIRY_WRITE_OFF;
        else return false;
        return true;
    }
    static bool parse(const std::string& s, AlertType& out) {
        if (s == "LOW_STOCK") out = AlertType::LOW_STOCK;
        else if (s == "OUT_OF_STOCK") out = AlertType::OUT_OF_STOCK;
        else if (s == "EXPIRED") out = AlertType::EXPIRED;
        else return false;
        return true;
    }
};

#endif
