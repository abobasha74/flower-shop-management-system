#pragma once

#include "ds/DynamicArray.hpp"
#include "models/CartItem.hpp"
#include <QString>

namespace FlowerShop::Models {

/**
 * @brief طلب عميل معلق يُدار عبر هيكل بيانات الطابور (Queue - FIFO)
 */
struct PendingOrder {
    int ticketId = 0;
    int customerId = 0;
    QString customerName;
    QString createdAt;
    double discount = 0.0;
    QString paymentMethod;
    QString notes;
    DS::DynamicArray<CartItem> items;

    double subtotal() const noexcept {
        double sum = 0.0;
        for (std::size_t i = 0; i < items.size(); ++i) {
            sum += items[i].lineTotal();
        }
        return sum;
    }

    double total() const noexcept {
        const double t = subtotal() - discount;
        return t > 0.0 ? t : 0.0;
    }

    int totalUnits() const noexcept {
        int units = 0;
        for (std::size_t i = 0; i < items.size(); ++i) {
            units += items[i].quantity;
        }
        return units;
    }
};

} // namespace FlowerShop::Models
