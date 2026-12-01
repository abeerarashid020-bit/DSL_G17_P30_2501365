#ifndef ALERT_H
#define ALERT_H

#include <string>
#include "Types.h"

// A notification waiting in the alert queue (oldest shown first).
class Alert {
public:
    std::string alertId;
    AlertType type;
    std::string sku;
    std::string batchId;      // empty for stock alerts
    std::string message;
    std::string createdAt;

    Alert() : type(AlertType::LOW_STOCK) {}
    Alert(const std::string& id, AlertType t, const std::string& productSku, const std::string& batch,
          const std::string& text, const std::string& time)
        : alertId(id), type(t), sku(productSku), batchId(batch), message(text), createdAt(time) {}
};

#endif
