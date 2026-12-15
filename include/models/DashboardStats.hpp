#pragma once

#include <QList>
#include <QString>

namespace FlowerShop::Models {

struct DailyMetric {
    QString isoDate;
    QString label;
    double revenue = 0.0;
    int ordersCount = 0;
    double profit = 0.0;
};

struct MonthlyMetric {
    QString yearMonth;
    QString label;
    double revenue = 0.0;
    int ordersCount = 0;
    double profit = 0.0;
};

struct TopProductMetric {
    int productId = 0;
    QString productName;
    QString category;
    QString imagePath;
    int unitsSold = 0;
    double revenue = 0.0;
};

struct DashboardStats {
    int totalProducts = 0;
    int availableProducts = 0;
    int lowStockProducts = 0;
    int outOfStockProducts = 0;
    int totalInventoryUnits = 0;
    double totalInventoryValue = 0.0;
    double totalSalesRevenue = 0.0;
    int totalOrdersCount = 0;
    int pendingOrdersCount = 0;
    double totalProfit = 0.0;
    bool hasCostData = false;
    QList<DailyMetric> dailySales;
    QList<TopProductMetric> topProducts;
};

} // namespace FlowerShop::Models
