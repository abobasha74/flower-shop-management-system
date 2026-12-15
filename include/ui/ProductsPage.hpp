#pragma once

#include "services/ShopManager.hpp"
#include "ui/FlowLayout.hpp"
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QStackedWidget>
#include <QTableWidget>
#include <QWidget>

namespace FlowerShop::UI {

/**
 * @brief شاشة إدارة المنتجات (إضافة، تعديل، حذف، فرز، بحث، وتبديل العرض بين البطاقات والجدول)
 */
class ProductsPage : public QWidget {
    Q_OBJECT

public:
    explicit ProductsPage(Services::ShopManager& manager, QWidget* parent = nullptr);

public slots:
    void refresh();
    void openAddProductDialog();
    void filterBySearch(const QString& text);

private slots:
    void openEditProductDialog(int productId);
    void deleteProductById(int productId);
    void adjustStockById(int productId);
    void changeImageById(int productId);

private:
    void populateGrid(const DS::DynamicArray<Models::Product>& products);
    void populateTable(const DS::DynamicArray<Models::Product>& products);
    void refreshCategoriesFilter();

    Services::ShopManager& manager_;
    QLineEdit* searchEdit_ = nullptr;
    QComboBox* categoryCombo_ = nullptr;
    QComboBox* stockFilterCombo_ = nullptr;
    QComboBox* sortCombo_ = nullptr;
    QPushButton* gridViewBtn_ = nullptr;
    QPushButton* tableViewBtn_ = nullptr;
    QLabel* countLabel_ = nullptr;

    QStackedWidget* viewStack_ = nullptr;
    QWidget* cardsContainer_ = nullptr;
    FlowLayout* cardsFlow_ = nullptr;
    QTableWidget* table_ = nullptr;
};

} // namespace FlowerShop::UI
