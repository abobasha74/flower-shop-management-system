#pragma once

#include "services/ShopManager.hpp"
#include "ui/SalesChartWidget.hpp"
#include "ui/StatCardWidget.hpp"
#include <QTableWidget>
#include <QVBoxLayout>
#include <QWidget>

namespace FlowerShop::UI {

/**
 * @brief شاشة لوحة التحكم الرئيسية بالإحصائيات الفعلية والرسوم البيانية والتنبيهات
 */
class DashboardPage : public QWidget {
    Q_OBJECT

public:
    explicit DashboardPage(Services::ShopManager& manager, QWidget* parent = nullptr);

public slots:
    void refresh();

signals:
    void navigateToPage(int pageIndex);
    void quickAddProductRequested();
    void quickAddCustomerRequested();

private:
    Services::ShopManager& manager_;
    StatCardWidget* revenueCard_ = nullptr;
    StatCardWidget* ordersCard_ = nullptr;
    StatCardWidget* totalProductsCard_ = nullptr;
    StatCardWidget* customersCard_ = nullptr;
    StatCardWidget* lowStockCard_ = nullptr;
    StatCardWidget* profitCard_ = nullptr;

    SalesChartWidget* chartWidget_ = nullptr;
    QTableWidget* recentSalesTable_ = nullptr;
    QVBoxLayout* topProductsLayout_ = nullptr;
    QVBoxLayout* lowStockLayout_ = nullptr;
    QWidget* topProductsHost_ = nullptr;
    QWidget* lowStockHost_ = nullptr;
};

} // namespace FlowerShop::UI
