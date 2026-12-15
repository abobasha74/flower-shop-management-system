#pragma once

#include "services/ShopManager.hpp"
#include "ui/StatCardWidget.hpp"
#include <QComboBox>
#include <QLineEdit>
#include <QTableWidget>
#include <QWidget>

namespace FlowerShop::UI {

/**
 * @brief شاشة إدارة المخزون وتتبع الكميات والتنبيهات وسجل حركات المخزون
 */
class InventoryPage : public QWidget {
    Q_OBJECT

public:
    explicit InventoryPage(Services::ShopManager& manager, QWidget* parent = nullptr);

public slots:
    void refresh();

private:
    void populateStockTable();
    void populateMovementsTable();

    Services::ShopManager& manager_;
    StatCardWidget* totalUnitsCard_ = nullptr;
    StatCardWidget* availCountCard_ = nullptr;
    StatCardWidget* lowCountCard_ = nullptr;
    StatCardWidget* outCountCard_ = nullptr;
    QLineEdit* searchEdit_ = nullptr;
    QComboBox* statusFilterCombo_ = nullptr;
    QTableWidget* stockTable_ = nullptr;
    QTableWidget* movementsTable_ = nullptr;
};

} // namespace FlowerShop::UI
