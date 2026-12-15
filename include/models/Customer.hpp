#pragma once

#include <QString>

namespace FlowerShop::Models {

/**
 * @brief نموذج بيانات العميل
 */
struct Customer {
    int id = 0;
    QString name;
    QString phone;
    QString address;
    QString notes;
    QString createdAt;
    int totalOrders = 0;
    double totalSpent = 0.0;
};

} // namespace FlowerShop::Models
