#pragma once

#include <QList>
#include <QString>
#include <optional>

namespace FlowerShop::Models {

/**
 * @brief بند تفصيلي داخل فاتورة البيع
 */
struct SaleItem {
    int id = 0;
    int saleId = 0;
    int productId = 0;
    QString productName;
    int quantity = 0;
    double unitPrice = 0.0;
    std::optional<double> unitCost;
    double totalPrice = 0.0;
};

/**
 * @brief فاتورة مبيعات مكتملة ومُخزنة في قاعدة البيانات
 */
struct Sale {
    int id = 0;
    QString receiptNumber;
    int customerId = 0;
    QString customerName;
    double subtotal = 0.0;
    double discount = 0.0;
    double totalAmount = 0.0;
    double estimatedProfit = 0.0;
    bool hasCostData = false;
    QString paymentMethod;
    QString notes;
    QString createdAt;
    QList<SaleItem> items;
};

} // namespace FlowerShop::Models
