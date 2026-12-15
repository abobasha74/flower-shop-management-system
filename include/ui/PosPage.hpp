#pragma once

#include "models/CartItem.hpp"
#include "models/PendingOrder.hpp"
#include "services/ShopManager.hpp"
#include "ui/FlowLayout.hpp"
#include <QButtonGroup>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWidget>

namespace FlowerShop::UI {

/**
 * @brief شاشة نقطة البيع التجارية (POS) مع كتالوج الصور وسلة المشتريات وطابور الطلبات المعلقة
 */
class PosPage : public QWidget {
    Q_OBJECT

public:
    explicit PosPage(Services::ShopManager& manager, QWidget* parent = nullptr);

public slots:
    void refreshCatalog();
    void refreshCustomers();
    void refreshQueueBanner();
    void loadPendingOrderIntoCart(const Models::PendingOrder& order);
    void onAddProductToCart(int productId);

private slots:
    void onQuickAddCustomer();
    void onHoldCurrentOrder();
    void onOpenPendingQueue();
    void onClearCart();
    void onConfirmSale();

private:
    void rebuildCategoryChips();
    void rebuildCartUi();
    void recalculateTotals();

    Services::ShopManager& manager_;

    // Catalog side
    QLineEdit* searchEdit_ = nullptr;
    QComboBox* sortCombo_ = nullptr;
    FlowLayout* categoryChipsLayout_ = nullptr;
    QButtonGroup* categoryGroup_ = nullptr;
    QWidget* chipsHost_ = nullptr;
    QWidget* catalogContainer_ = nullptr;
    FlowLayout* catalogFlow_ = nullptr;
    QString selectedCategory_;

    // Cart side
    QComboBox* customerCombo_ = nullptr;
    QPushButton* queueInfoBtn_ = nullptr;
    QWidget* cartListHost_ = nullptr;
    QVBoxLayout* cartListLayout_ = nullptr;
    QDoubleSpinBox* discountSpin_ = nullptr;
    QComboBox* paymentCombo_ = nullptr;
    QLineEdit* notesEdit_ = nullptr;
    QLabel* subtotalLbl_ = nullptr;
    QLabel* discountLbl_ = nullptr;
    QLabel* totalLbl_ = nullptr;
    QLabel* itemsCountLbl_ = nullptr;
    QPushButton* confirmSaleBtn_ = nullptr;
    QPushButton* holdOrderBtn_ = nullptr;

    DS::DynamicArray<Models::CartItem> cartItems_;
};

} // namespace FlowerShop::UI
