#pragma once

#include "services/ShopManager.hpp"
#include "ui/StatCardWidget.hpp"
#include <QCheckBox>
#include <QDateEdit>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QWidget>

namespace FlowerShop::UI {

/**
 * @brief شاشة سجل المبيعات والفواتير والبحث برقم الفاتورة أو التصفية بالتاريخ وعرض التفاصيل
 */
class SalesHistoryPage : public QWidget {
    Q_OBJECT

public:
    explicit SalesHistoryPage(Services::ShopManager& manager, QWidget* parent = nullptr);

public slots:
    void refresh();

private slots:
    void onSaleSelected();
    void onOpenSelectedReceipt();

private:
    Services::ShopManager& manager_;
    StatCardWidget* countCard_ = nullptr;
    StatCardWidget* revenueCard_ = nullptr;
    StatCardWidget* avgCard_ = nullptr;

    QLineEdit* searchEdit_ = nullptr;
    QCheckBox* filterDateCheck_ = nullptr;
    QDateEdit* fromDateEdit_ = nullptr;
    QDateEdit* toDateEdit_ = nullptr;
    QTableWidget* salesTable_ = nullptr;

    QLabel* detailTitleLbl_ = nullptr;
    QLabel* detailStatusLbl_ = nullptr;
    QLabel* detailMetaLbl_ = nullptr;
    QTableWidget* itemsTable_ = nullptr;
    QPushButton* receiptBtn_ = nullptr;
    int selectedSaleId_ = 0;
};

} // namespace FlowerShop::UI
