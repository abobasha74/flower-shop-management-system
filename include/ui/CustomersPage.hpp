#pragma once

#include "services/ShopManager.hpp"
#include "ui/StatCardWidget.hpp"
#include <QLabel>
#include <QLineEdit>
#include <QTableWidget>
#include <QWidget>

namespace FlowerShop::UI {

/**
 * @brief شاشة إدارة العملاء وسجل مشتريات كل عميل
 */
class CustomersPage : public QWidget {
    Q_OBJECT

public:
    explicit CustomersPage(Services::ShopManager& manager, QWidget* parent = nullptr);

public slots:
    void refresh();
    void openAddCustomerDialog();

private slots:
    void onCustomerSelected();
    void editCustomerById(int customerId);
    void deleteCustomerById(int customerId);

private:
    void loadPurchaseHistoryFor(int customerId, const QString& customerName);

    Services::ShopManager& manager_;
    StatCardWidget* totalCustCard_ = nullptr;
    StatCardWidget* totalOrdersCard_ = nullptr;
    StatCardWidget* totalSpentCard_ = nullptr;
    QLineEdit* searchEdit_ = nullptr;
    QTableWidget* customersTable_ = nullptr;
    QLabel* detailsTitleLbl_ = nullptr;
    QLabel* detailsMetaLbl_ = nullptr;
    QTableWidget* historyTable_ = nullptr;
    int selectedCustomerId_ = 0;
};

} // namespace FlowerShop::UI
