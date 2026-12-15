#pragma once

#include <QString>
#include <optional>

namespace FlowerShop::Models {

/**
 * @brief نموذج بيانات المنتج (الباقة / الوردة)
 * Domain model representing a flower shop product/bouquet.
 */
struct Product {
    int id = 0;
    QString name;
    QString category;
    QString description;
    double price = 0.0;
    std::optional<double> costPrice;
    int quantity = 0;
    QString imagePath;
    bool available = true;
    int totalSold = 0;
    QString createdAt;
    QString updatedAt;

    bool isOutOfStock() const noexcept {
        return quantity <= 0;
    }

    bool isLowStock(int threshold) const noexcept {
        return quantity > 0 && quantity <= threshold;
    }

    bool isEffectivelyAvailable() const noexcept {
        return available && quantity > 0;
    }
};

} // namespace FlowerShop::Models
