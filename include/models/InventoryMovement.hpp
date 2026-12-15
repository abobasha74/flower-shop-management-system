#pragma once

#include <QString>

namespace FlowerShop::Models {

/**
 * @brief حركة مخزون مسجلة في سجل حركات المخزون
 */
struct InventoryMovement {
    int id = 0;
    int productId = 0;
    QString productName;
    QString movementType;
    int quantityChange = 0;
    int previousQuantity = 0;
    int newQuantity = 0;
    QString note;
    QString createdAt;
};

} // namespace FlowerShop::Models
