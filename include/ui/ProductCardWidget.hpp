#pragma once

#include "models/Product.hpp"
#include <QFrame>
#include <QLabel>
#include <QPushButton>

namespace FlowerShop::UI {

/**
 * @brief بطاقة منتج عصرية تُستخدم في نقطة البيع وإدارة المنتجات
 */
class ProductCardWidget : public QFrame {
    Q_OBJECT

public:
    enum class Mode {
        PosCatalog,
        Management
    };

    explicit ProductCardWidget(const Models::Product& product,
                               Mode mode,
                               const QString& appRoot,
                               const QString& currency,
                               int lowStockThreshold,
                               QWidget* parent = nullptr);

    int productId() const noexcept { return product_.id; }

signals:
    void addToCartRequested(int productId);
    void editRequested(int productId);
    void deleteRequested(int productId);
    void stockRequested(int productId);

protected:
    void mouseDoubleClickEvent(QMouseEvent* event) override;

private:
    Models::Product product_;
    Mode mode_;
};

} // namespace FlowerShop::UI
