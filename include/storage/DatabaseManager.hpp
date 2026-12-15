#pragma once

#include "ds/Queue.hpp"
#include "models/Customer.hpp"
#include "models/DashboardStats.hpp"
#include "models/InventoryMovement.hpp"
#include "models/PendingOrder.hpp"
#include "models/Product.hpp"
#include "models/Sale.hpp"
#include "models/ShopSettings.hpp"
#include <QList>
#include <QSqlDatabase>
#include <QString>
#include <optional>

namespace FlowerShop::Storage {

/**
 * @brief طبقة التخزين الدائم باستخدام SQLite عبر Qt SQL
 * Manages schema initialization, atomic transactions, CRUD operations, backup & restore.
 */
class DatabaseManager {
public:
    explicit DatabaseManager(const QString& dbPath, const QString& connectionName = QStringLiteral("flower_shop_conn"));
    ~DatabaseManager();

    DatabaseManager(const DatabaseManager&) = delete;
    DatabaseManager& operator=(const DatabaseManager&) = delete;

    bool initialize(bool seedDefaultsIfEmpty = true, QString* outError = nullptr);
    void close();

    QString databasePath() const { return dbPath_; }
    bool isOpen() const;

    // المنتجات (Products)
    QList<Models::Product> loadAllProducts(QString* outError = nullptr) const;
    std::optional<Models::Product> insertProduct(const Models::Product& product, QString* outError = nullptr);
    bool insertProductWithExplicitId(const Models::Product& product, QString* outError = nullptr);
    bool updateProduct(const Models::Product& product, QString* outError = nullptr);
    bool deleteProduct(int productId, QString* outError = nullptr);
    bool updateProductStock(int productId, int newQuantity, QString* outError = nullptr);

    // العملاء (Customers)
    QList<Models::Customer> loadAllCustomers(QString* outError = nullptr) const;
    std::optional<Models::Customer> insertCustomer(const Models::Customer& customer, QString* outError = nullptr);
    bool updateCustomer(const Models::Customer& customer, QString* outError = nullptr);
    bool deleteCustomer(int customerId, QString* outError = nullptr);

    // المبيعات والفواتير (Sales & Sale Items) - تنفيذ ذري داخل Transaction
    std::optional<Models::Sale> recordSaleTransaction(const Models::Sale& saleDraft, QString* outError = nullptr);
    QList<Models::Sale> loadSales(const QString& fromIsoDate = QString(),
                                  const QString& toIsoDate = QString(),
                                  const QString& receiptSearch = QString(),
                                  int customerIdFilter = 0,
                                  QString* outError = nullptr) const;
    std::optional<Models::Sale> loadSaleById(int saleId, QString* outError = nullptr) const;
    QString generateNextReceiptNumber() const;

    // حركات المخزون (Inventory Movements)
    bool insertInventoryMovement(const Models::InventoryMovement& movement, QString* outError = nullptr);
    QList<Models::InventoryMovement> loadInventoryMovements(int limit = 300, QString* outError = nullptr) const;

    // الطلبات المعلقة (Pending Orders Queue persistence)
    bool savePendingOrdersQueue(const DS::Queue<Models::PendingOrder>& queue, QString* outError = nullptr);
    QList<Models::PendingOrder> loadPendingOrders(QString* outError = nullptr) const;

    // الإعدادات (Shop Settings)
    Models::ShopSettings loadSettings(QString* outError = nullptr) const;
    bool saveSettings(const Models::ShopSettings& settings, QString* outError = nullptr);

    // الإحصائيات والتقارير المحسوبة من البيانات الفعلية
    Models::DashboardStats computeDashboardStats(int lowStockThreshold, int pendingQueueCount, QString* outError = nullptr) const;
    QList<Models::DailyMetric> computeDailyReport(const QString& fromIsoDate, const QString& toIsoDate, QString* outError = nullptr) const;
    QList<Models::MonthlyMetric> computeMonthlyReport(QString* outError = nullptr) const;
    QList<Models::TopProductMetric> computeTopProductsReport(const QString& fromIsoDate, const QString& toIsoDate, int limit = 20, QString* outError = nullptr) const;

    // النسخ الاحتياطي والاستعادة
    bool backupDatabase(const QString& destinationPath, QString* outError = nullptr);
    bool restoreDatabase(const QString& sourcePath, QString* outError = nullptr);

private:
    bool createTables(QString* outError);
    bool seedInitialData(QString* outError);
    bool validateBackupSchema(const QString& candidateDbPath, QString* outError) const;
    QSqlDatabase database() const;

    QString dbPath_;
    QString connectionName_;
};

} // namespace FlowerShop::Storage
