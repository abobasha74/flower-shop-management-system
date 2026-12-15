#pragma once

#include <QString>
#include <optional>

namespace FlowerShop::Models {

/**
 * @brief عنصر داخل سلة المبيعات في نقطة البيع
 */
struct CartItem {
    int productId = 0;
    QString productName;
    QString imagePath;
    double unitPrice = 0.0;
    std::optional<double> costPrice;
    int quantity = 1;
    int maxStock = 0;

    double lineTotal() const noexcept {
        return unitPrice * static_cast<double>(quantity);
    }
};

} // namespace FlowerShop::Models
