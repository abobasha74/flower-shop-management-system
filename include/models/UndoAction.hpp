#pragma once

#include "models/Product.hpp"
#include <QString>

namespace FlowerShop::Models {

/**
 * @brief عملية قابلة للتراجع تُحفظ في المكدس (Stack - LIFO)
 */
struct UndoAction {
    enum class Type {
        AddProduct,
        EditProduct,
        DeleteProduct,
        AdjustStock
    };

    Type type = Type::EditProduct;
    QString description;
    QString timestamp;
    Product beforeState;
    Product afterState;
    int stockDelta = 0;
};

} // namespace FlowerShop::Models
