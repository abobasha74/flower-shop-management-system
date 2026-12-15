#pragma once

#include "services/ShopManager.hpp"
#include "ui/SalesChartWidget.hpp"
#include "ui/StatCardWidget.hpp"
#include <QCheckBox>
#include <QDateEdit>
#include <QTableWidget>
#include <QWidget>

namespace FlowerShop::UI {

/**
 * @brief شاشة التقارير والتحليلات المالية وإحصائيات المخزون وتصدير البيانات إلى CSV
 */
class ReportsPage : public QWidget {
    Q_OBJECT

public:
    explicit ReportsPage(Services::ShopManager& manager, QWidget* parent = nullptr);

public slots:
    void refresh();

private slots:
    void onExportCsv();

private:
    Services::ShopManager& manager_;
    QCheckBox* useRangeCheck_ = nullptr;
    QDateEdit* fromDate_ = nullptr;
    QDateEdit* toDate_ = nullptr;

    StatCardWidget* revKpiCard_ = nullptr;
    StatCardWidget* ordersKpiCard_ = nullptr;
    StatCardWidget* avgKpiCard_ = nullptr;
    StatCardWidget* profitKpiCard_ = nullptr;

    SalesChartWidget* chartWidget_ = nullptr;
    QTableWidget* dailyTable_ = nullptr;
    QTableWidget* monthlyTable_ = nullptr;
    QTableWidget* topProductsTable_ = nullptr;
    QTableWidget* inventoryStatsTable_ = nullptr;
};

} // namespace FlowerShop::UI
