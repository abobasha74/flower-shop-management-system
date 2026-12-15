#pragma once

#include "ds/BinarySearchTree.hpp"
#include "ds/DynamicArray.hpp"
#include "ds/Queue.hpp"
#include "ds/SearchingAlgorithms.hpp"
#include "ds/SinglyLinkedList.hpp"
#include "ds/SortingAlgorithms.hpp"
#include "ds/Stack.hpp"
#include "models/Customer.hpp"
#include "models/DashboardStats.hpp"
#include "models/InventoryMovement.hpp"
#include "models/PendingOrder.hpp"
#include "models/Product.hpp"
#include "models/Sale.hpp"
#include "models/ShopSettings.hpp"
#include "models/UndoAction.hpp"
#include "storage/DatabaseManager.hpp"

#include <QObject>
#include <QStringList>
#include <optional>

namespace FlowerShop::Services {

enum class ProductSortOrder {
    DefaultIdAsc,
    PopularityDesc,
    PriceAsc,
    PriceDesc,
    NameAsc,
    NameDesc,
    StockAsc
};

enum class StockFilter {
    All,
    AvailableOnly,
    LowStockOnly,
    OutOfStockOnly
};

/**
 * @brief مدير العمليات والمنطق التجاري (يربط هياكل البيانات اليدوية بقاعدة البيانات والواجهة)
 * Central business service orchestrating SinglyLinkedList, BST, Queue, Stack, manual Sort/Search, and SQLite.
 */
class ShopManager : public QObject {
    Q_OBJECT

public:
    explicit ShopManager(Storage::DatabaseManager& db, const QString& appRoot, QObject* parent = nullptr);

    bool loadInitialState(QString* outError = nullptr);
    QString appRoot() const { return appRoot_; }

    // === إدارة المنتجات باستخدام القائمة المترابطة وشجرة البحث الثنائية ===
    DS::DynamicArray<Models::Product> queryProducts(
        const QString& searchText = QString(),
        const QString& categoryFilter = QString(),
        StockFilter stockFilter = StockFilter::All,
        ProductSortOrder sortOrder = ProductSortOrder::DefaultIdAsc,
        bool onlyActiveForPos = false) const;

    std::optional<Models::Product> findProductByIdBst(int productId) const;
    std::optional<Models::Product> findProductByIdBinarySearch(int productId) const;
    QStringList categories() const;

    bool addProduct(Models::Product product, QString* outError = nullptr);
    bool updateProduct(const Models::Product& updated, QString* outError = nullptr);
    bool deleteProduct(int productId, QString* outError = nullptr);
    bool adjustStock(int productId, int newQuantity, const QString& movementType, const QString& note, QString* outError = nullptr);

    // === إدارة التراجع والعمليات الأخيرة باستخدام المكدس (Stack) ===
    bool canUndo() const noexcept { return !undoStack_.isEmpty(); }
    int undoCount() const noexcept { return static_cast<int>(undoStack_.size()); }
    QString nextUndoDescription() const;
    bool undoLastAction(QString* outDescription = nullptr, QString* outError = nullptr);
    const DS::Stack<Models::UndoAction>& undoStack() const noexcept { return undoStack_; }

    // === إدارة الطلبات المعلقة باستخدام الطابور (Queue - FIFO) ===
    int enqueuePendingOrder(const Models::PendingOrder& orderDraft, QString* outError = nullptr);
    std::optional<Models::PendingOrder> dequeueNextPendingOrder(QString* outError = nullptr);
    bool removePendingOrderByTicket(int ticketId, QString* outError = nullptr);
    int pendingOrdersCount() const noexcept { return static_cast<int>(pendingOrdersQueue_.size()); }
    const DS::Queue<Models::PendingOrder>& pendingOrdersQueue() const noexcept { return pendingOrdersQueue_; }

    // === إدارة المبيعات (POS) ===
    std::optional<Models::Sale> completeSale(const Models::Sale& saleDraft, QString* outError = nullptr);
    QList<Models::Sale> getSales(const QString& fromIsoDate = QString(),
                                 const QString& toIsoDate = QString(),
                                 const QString& receiptSearch = QString(),
                                 int customerIdFilter = 0,
                                 QString* outError = nullptr) const;
    std::optional<Models::Sale> getSaleById(int saleId, QString* outError = nullptr) const;

    // === إدارة العملاء ===
    QList<Models::Customer> getCustomers(const QString& searchText = QString(), QString* outError = nullptr) const;
    std::optional<Models::Customer> addCustomer(const Models::Customer& customer, QString* outError = nullptr);
    bool updateCustomer(const Models::Customer& customer, QString* outError = nullptr);
    bool deleteCustomer(int customerId, QString* outError = nullptr);

    // === المخزون والتقارير والإعدادات ===
    QList<Models::InventoryMovement> getInventoryMovements(int limit = 300, QString* outError = nullptr) const;
    Models::DashboardStats getDashboardStats(QString* outError = nullptr) const;
    QList<Models::DailyMetric> getDailyReport(const QString& fromIsoDate, const QString& toIsoDate, QString* outError = nullptr) const;
    QList<Models::MonthlyMetric> getMonthlyReport(QString* outError = nullptr) const;
    QList<Models::TopProductMetric> getTopProductsReport(const QString& fromIsoDate, const QString& toIsoDate, int limit = 25, QString* outError = nullptr) const;

    bool exportReportToCsv(const QString& filePath, const QString& fromIsoDate, const QString& toIsoDate, QString* outError = nullptr) const;

    Models::ShopSettings settings() const { return settings_; }
    bool updateSettings(const Models::ShopSettings& newSettings, QString* outError = nullptr);

    bool backupDatabase(const QString& destPath, QString* outError = nullptr);
    bool restoreDatabase(const QString& srcPath, QString* outError = nullptr);

    // معلومات حية عن هياكل البيانات للعرض التوضيحي والاختبار
    const DS::SinglyLinkedList<Models::Product>& productsLinkedList() const noexcept { return productsList_; }
    const DS::BinarySearchTree<int, Models::Product>& productBstIndex() const noexcept { return productIdIndex_; }

signals:
    void productsChanged();
    void salesChanged();
    void customersChanged();
    void inventoryChanged();
    void pendingQueueChanged();
    void undoStackChanged();
    void settingsChanged();
    void dataReloaded();

private:
    void rebuildProductStructuresFromDb();
    void syncProductUpdateInMemory(const Models::Product& prod);

    Storage::DatabaseManager& db_;
    QString appRoot_;
    Models::ShopSettings settings_;

    // هياكل البيانات اليدوية المطلوبة في المشروع
    DS::SinglyLinkedList<Models::Product> productsList_;
    DS::BinarySearchTree<int, Models::Product> productIdIndex_;
    DS::Queue<Models::PendingOrder> pendingOrdersQueue_;
    DS::Stack<Models::UndoAction> undoStack_;

    int nextTicketCounter_ = 101;
};

} // namespace FlowerShop::Services
