#include "services/ShopManager.hpp"
#include "utils/ArabicUtils.hpp"

#include <QFile>
#include <QSet>
#include <QTextStream>
#include <algorithm>

namespace FlowerShop::Services {

ShopManager::ShopManager(Storage::DatabaseManager& db, const QString& appRoot, QObject* parent)
    : QObject(parent), db_(db), appRoot_(appRoot) {}

bool ShopManager::loadInitialState(QString* outError) {
    if (!db_.isOpen()) {
        if (outError) {
            *outError = QStringLiteral("قاعدة البيانات غير متصلة.");
        }
        return false;
    }

    settings_ = db_.loadSettings(outError);
    rebuildProductStructuresFromDb();

    pendingOrdersQueue_.clear();
    nextTicketCounter_ = 101;
    const QList<Models::PendingOrder> pending = db_.loadPendingOrders(outError);
    for (const auto& po : pending) {
        pendingOrdersQueue_.enqueue(po);
        if (po.ticketId >= nextTicketCounter_) {
            nextTicketCounter_ = po.ticketId + 1;
        }
    }

    undoStack_.clear();
    emit dataReloaded();
    return true;
}

void ShopManager::rebuildProductStructuresFromDb() {
    productsList_.clear();
    productIdIndex_.clear();

    const QList<Models::Product> all = db_.loadAllProducts();
    for (const auto& p : all) {
        productsList_.pushBack(p);
        productIdIndex_.insert(p.id, p);
    }
}

void ShopManager::syncProductUpdateInMemory(const Models::Product& prod) {
    productsList_.updateIf(
        [&](const Models::Product& item) { return item.id == prod.id; },
        [&](Models::Product& item) { item = prod; });
    productIdIndex_.insert(prod.id, prod);
}

std::optional<Models::Product> ShopManager::findProductByIdBst(int productId) const {
    const Models::Product* found = productIdIndex_.search(productId);
    if (!found) {
        return std::nullopt;
    }
    return *found;
}

std::optional<Models::Product> ShopManager::findProductByIdBinarySearch(int productId) const {
    DS::DynamicArray<Models::Product> arr = productsList_.toDynamicArray();
    DS::SortingAlgorithms::mergeSort(arr, [](const Models::Product& a, const Models::Product& b) {
        return a.id < b.id;
    });
    const int idx = DS::SearchingAlgorithms::binarySearch(
        arr, productId, [](const Models::Product& p) { return p.id; });
    if (idx < 0) {
        return std::nullopt;
    }
    return arr[static_cast<std::size_t>(idx)];
}

QStringList ShopManager::categories() const {
    QSet<QString> unique;
    productsList_.forEach([&](const Models::Product& p) {
        if (!p.category.trimmed().isEmpty()) {
            unique.insert(p.category.trimmed());
        }
    });
    QStringList list = unique.values();
    std::sort(list.begin(), list.end(), [](const QString& a, const QString& b) {
        return Utils::ArabicUtils::compareArabic(a, b) < 0;
    });
    return list;
}

DS::DynamicArray<Models::Product> ShopManager::queryProducts(
    const QString& searchText,
    const QString& categoryFilter,
    StockFilter stockFilter,
    ProductSortOrder sortOrder,
    bool onlyActiveForPos) const {
    // 1. Copy current catalog from manual SinglyLinkedList into manual DynamicArray
    DS::DynamicArray<Models::Product> candidates = productsList_.toDynamicArray();

    // 2. If query starts with '#' or is purely numeric, check BST for fast ID match
    const QString trimmed = searchText.trimmed();
    int numericId = -1;
    if (!trimmed.isEmpty()) {
        QString idStr = trimmed;
        if (idStr.startsWith(QLatin1Char('#'))) {
            idStr = idStr.mid(1).trimmed();
        }
        bool ok = false;
        const int parsed = idStr.toInt(&ok);
        if (ok && parsed > 0) {
            numericId = parsed;
        }
    }

    // 3. Apply manual Linear Search with Arabic text normalization + filters
    DS::DynamicArray<Models::Product> filtered = DS::SearchingAlgorithms::linearSearchAll(
        candidates, [&](const Models::Product& p) {
            if (onlyActiveForPos && !p.available) {
                return false;
            }
            if (!categoryFilter.isEmpty() && categoryFilter != QStringLiteral("الكل")) {
                if (p.category.trimmed() != categoryFilter.trimmed()) {
                    return false;
                }
            }
            switch (stockFilter) {
            case StockFilter::All:
                break;
            case StockFilter::AvailableOnly:
                if (!p.isEffectivelyAvailable()) {
                    return false;
                }
                break;
            case StockFilter::LowStockOnly:
                if (!p.isLowStock(settings_.lowStockThreshold)) {
                    return false;
                }
                break;
            case StockFilter::OutOfStockOnly:
                if (!p.isOutOfStock()) {
                    return false;
                }
                break;
            }
            if (!trimmed.isEmpty()) {
                const bool idMatch = (numericId > 0) && (p.id == numericId);
                const bool textMatch =
                    Utils::ArabicUtils::containsArabicNormalized(p.name, trimmed) ||
                    Utils::ArabicUtils::containsArabicNormalized(p.category, trimmed) ||
                    Utils::ArabicUtils::containsArabicNormalized(p.description, trimmed);
                if (!idMatch && !textMatch) {
                    return false;
                }
            }
            return true;
        });

    // 4. Sort using manual QuickSort / MergeSort algorithms
    switch (sortOrder) {
    case ProductSortOrder::DefaultIdAsc:
        DS::SortingAlgorithms::insertionSort(filtered, [](const Models::Product& a, const Models::Product& b) {
            return a.id < b.id;
        });
        break;
    case ProductSortOrder::PopularityDesc:
        DS::SortingAlgorithms::quickSort(filtered, [](const Models::Product& a, const Models::Product& b) {
            if (a.totalSold != b.totalSold) {
                return a.totalSold > b.totalSold;
            }
            return a.id < b.id;
        });
        break;
    case ProductSortOrder::PriceAsc:
        DS::SortingAlgorithms::quickSort(filtered, [](const Models::Product& a, const Models::Product& b) {
            if (a.price != b.price) {
                return a.price < b.price;
            }
            return a.id < b.id;
        });
        break;
    case ProductSortOrder::PriceDesc:
        DS::SortingAlgorithms::quickSort(filtered, [](const Models::Product& a, const Models::Product& b) {
            if (a.price != b.price) {
                return a.price > b.price;
            }
            return a.id < b.id;
        });
        break;
    case ProductSortOrder::NameAsc:
        DS::SortingAlgorithms::mergeSort(filtered, [](const Models::Product& a, const Models::Product& b) {
            return Utils::ArabicUtils::compareArabic(a.name, b.name) < 0;
        });
        break;
    case ProductSortOrder::NameDesc:
        DS::SortingAlgorithms::mergeSort(filtered, [](const Models::Product& a, const Models::Product& b) {
            return Utils::ArabicUtils::compareArabic(a.name, b.name) > 0;
        });
        break;
    case ProductSortOrder::StockAsc:
        DS::SortingAlgorithms::mergeSort(filtered, [](const Models::Product& a, const Models::Product& b) {
            if (a.quantity != b.quantity) {
                return a.quantity < b.quantity;
            }
            return a.id < b.id;
        });
        break;
    }

    return filtered;
}

bool ShopManager::addProduct(Models::Product product, QString* outError) {
    if (product.name.trimmed().isEmpty()) {
        if (outError) {
            *outError = QStringLiteral("يرجى إدخال اسم المنتج.");
        }
        return false;
    }
    if (product.price < 0.0) {
        if (outError) {
            *outError = QStringLiteral("سعر البيع يجب أن يكون صفراً أو أكبر.");
        }
        return false;
    }
    if (product.quantity < 0) {
        if (outError) {
            *outError = QStringLiteral("الكمية لا يمكن أن تكون سالبة.");
        }
        return false;
    }

    const auto inserted = db_.insertProduct(product, outError);
    if (!inserted.has_value()) {
        return false;
    }

    productsList_.pushBack(*inserted);
    productIdIndex_.insert(inserted->id, *inserted);

    if (inserted->quantity > 0) {
        Models::InventoryMovement mov;
        mov.productId = inserted->id;
        mov.productName = inserted->name;
        mov.movementType = QStringLiteral("توريد");
        mov.quantityChange = inserted->quantity;
        mov.previousQuantity = 0;
        mov.newQuantity = inserted->quantity;
        mov.note = QStringLiteral("إضافة منتج جديد للكتالوج");
        db_.insertInventoryMovement(mov);
    }

    Models::UndoAction undo;
    undo.type = Models::UndoAction::Type::AddProduct;
    undo.description = QStringLiteral("إضافة منتج: ") + inserted->name;
    undo.timestamp = Utils::ArabicUtils::currentIsoTimestamp();
    undo.afterState = *inserted;
    undoStack_.push(undo);

    emit productsChanged();
    emit inventoryChanged();
    emit undoStackChanged();
    return true;
}

bool ShopManager::updateProduct(const Models::Product& updated, QString* outError) {
    const auto existingOpt = findProductByIdBst(updated.id);
    if (!existingOpt.has_value()) {
        if (outError) {
            *outError = QStringLiteral("المنتج المطلوب غير موجود.");
        }
        return false;
    }
    if (updated.name.trimmed().isEmpty()) {
        if (outError) {
            *outError = QStringLiteral("يرجى إدخال اسم المنتج.");
        }
        return false;
    }
    if (updated.price < 0.0 || updated.quantity < 0) {
        if (outError) {
            *outError = QStringLiteral("القيم المدخلة للسعر أو الكمية غير صالحة.");
        }
        return false;
    }

    const Models::Product before = *existingOpt;
    if (!db_.updateProduct(updated, outError)) {
        return false;
    }

    Models::Product merged = updated;
    merged.totalSold = before.totalSold;
    merged.createdAt = before.createdAt;
    merged.updatedAt = Utils::ArabicUtils::currentIsoTimestamp();
    syncProductUpdateInMemory(merged);

    if (before.quantity != updated.quantity) {
        Models::InventoryMovement mov;
        mov.productId = updated.id;
        mov.productName = updated.name;
        mov.movementType = QStringLiteral("تعديل يدوي");
        mov.quantityChange = updated.quantity - before.quantity;
        mov.previousQuantity = before.quantity;
        mov.newQuantity = updated.quantity;
        mov.note = QStringLiteral("تحديث بيانات المنتج");
        db_.insertInventoryMovement(mov);
    }

    Models::UndoAction undo;
    undo.type = Models::UndoAction::Type::EditProduct;
    undo.description = QStringLiteral("تعديل منتج: ") + updated.name;
    undo.timestamp = Utils::ArabicUtils::currentIsoTimestamp();
    undo.beforeState = before;
    undo.afterState = merged;
    undoStack_.push(undo);

    emit productsChanged();
    emit inventoryChanged();
    emit undoStackChanged();
    return true;
}

bool ShopManager::deleteProduct(int productId, QString* outError) {
    const auto existingOpt = findProductByIdBst(productId);
    if (!existingOpt.has_value()) {
        if (outError) {
            *outError = QStringLiteral("المنتج المطلوب حذفه غير موجود.");
        }
        return false;
    }
    const Models::Product before = *existingOpt;

    if (!db_.deleteProduct(productId, outError)) {
        return false;
    }

    productsList_.removeFirstIf([productId](const Models::Product& p) { return p.id == productId; });
    productIdIndex_.remove(productId);

    Models::UndoAction undo;
    undo.type = Models::UndoAction::Type::DeleteProduct;
    undo.description = QStringLiteral("حذف منتج: ") + before.name;
    undo.timestamp = Utils::ArabicUtils::currentIsoTimestamp();
    undo.beforeState = before;
    undoStack_.push(undo);

    emit productsChanged();
    emit inventoryChanged();
    emit undoStackChanged();
    return true;
}

bool ShopManager::adjustStock(int productId, int newQuantity, const QString& movementType, const QString& note, QString* outError) {
    const auto existingOpt = findProductByIdBst(productId);
    if (!existingOpt.has_value()) {
        if (outError) {
            *outError = QStringLiteral("المنتج غير موجود.");
        }
        return false;
    }
    if (newQuantity < 0) {
        if (outError) {
            *outError = QStringLiteral("لا يمكن أن تكون الكمية أقل من صفر.");
        }
        return false;
    }

    const Models::Product before = *existingOpt;
    if (!db_.updateProductStock(productId, newQuantity, outError)) {
        return false;
    }

    Models::Product after = before;
    after.quantity = newQuantity;
    after.updatedAt = Utils::ArabicUtils::currentIsoTimestamp();
    syncProductUpdateInMemory(after);

    Models::InventoryMovement mov;
    mov.productId = productId;
    mov.productName = before.name;
    mov.movementType = movementType.isEmpty() ? QStringLiteral("تعديل يدوي") : movementType;
    mov.quantityChange = newQuantity - before.quantity;
    mov.previousQuantity = before.quantity;
    mov.newQuantity = newQuantity;
    mov.note = note;
    db_.insertInventoryMovement(mov);

    Models::UndoAction undo;
    undo.type = Models::UndoAction::Type::AdjustStock;
    undo.description = QStringLiteral("تعديل مخزون: ") + before.name;
    undo.timestamp = Utils::ArabicUtils::currentIsoTimestamp();
    undo.beforeState = before;
    undo.afterState = after;
    undo.stockDelta = newQuantity - before.quantity;
    undoStack_.push(undo);

    emit productsChanged();
    emit inventoryChanged();
    emit undoStackChanged();
    return true;
}

QString ShopManager::nextUndoDescription() const {
    if (undoStack_.isEmpty()) {
        return QString();
    }
    return undoStack_.peek().description;
}

bool ShopManager::undoLastAction(QString* outDescription, QString* outError) {
    if (undoStack_.isEmpty()) {
        if (outError) {
            *outError = QStringLiteral("لا توجد عمليات متاحة للتراجع.");
        }
        return false;
    }

    Models::UndoAction action;
    undoStack_.pop(action);

    bool ok = false;
    switch (action.type) {
    case Models::UndoAction::Type::AddProduct: {
        ok = db_.deleteProduct(action.afterState.id, outError);
        if (ok) {
            productsList_.removeFirstIf([&](const Models::Product& p) { return p.id == action.afterState.id; });
            productIdIndex_.remove(action.afterState.id);
        }
        break;
    }
    case Models::UndoAction::Type::EditProduct: {
        ok = db_.updateProduct(action.beforeState, outError);
        if (ok) {
            syncProductUpdateInMemory(action.beforeState);
        }
        break;
    }
    case Models::UndoAction::Type::DeleteProduct: {
        ok = db_.insertProductWithExplicitId(action.beforeState, outError);
        if (ok) {
            productsList_.pushBack(action.beforeState);
            productIdIndex_.insert(action.beforeState.id, action.beforeState);
        }
        break;
    }
    case Models::UndoAction::Type::AdjustStock: {
        ok = db_.updateProductStock(action.beforeState.id, action.beforeState.quantity, outError);
        if (ok) {
            syncProductUpdateInMemory(action.beforeState);
            Models::InventoryMovement mov;
            mov.productId = action.beforeState.id;
            mov.productName = action.beforeState.name;
            mov.movementType = QStringLiteral("تراجع");
            mov.quantityChange = action.beforeState.quantity - action.afterState.quantity;
            mov.previousQuantity = action.afterState.quantity;
            mov.newQuantity = action.beforeState.quantity;
            mov.note = QStringLiteral("تراجع عن تعديل المخزون السابق");
            db_.insertInventoryMovement(mov);
        }
        break;
    }
    }

    if (!ok) {
        // Restore action back to stack if DB failed
        undoStack_.push(action);
        return false;
    }

    if (outDescription) {
        *outDescription = action.description;
    }
    emit productsChanged();
    emit inventoryChanged();
    emit undoStackChanged();
    return true;
}

int ShopManager::enqueuePendingOrder(const Models::PendingOrder& orderDraft, QString* outError) {
    Models::PendingOrder order = orderDraft;
    order.ticketId = nextTicketCounter_++;
    if (order.createdAt.isEmpty()) {
        order.createdAt = Utils::ArabicUtils::currentIsoTimestamp();
    }
    if (order.customerName.trimmed().isEmpty()) {
        order.customerName = QStringLiteral("عميل نقدي");
    }

    pendingOrdersQueue_.enqueue(order);
    db_.savePendingOrdersQueue(pendingOrdersQueue_, outError);
    emit pendingQueueChanged();
    return order.ticketId;
}

std::optional<Models::PendingOrder> ShopManager::dequeueNextPendingOrder(QString* outError) {
    if (pendingOrdersQueue_.isEmpty()) {
        return std::nullopt;
    }
    Models::PendingOrder nextOrder;
    pendingOrdersQueue_.dequeue(nextOrder);
    db_.savePendingOrdersQueue(pendingOrdersQueue_, outError);
    emit pendingQueueChanged();
    return nextOrder;
}

bool ShopManager::removePendingOrderByTicket(int ticketId, QString* outError) {
    const bool removed = pendingOrdersQueue_.removeFirstIf(
        [ticketId](const Models::PendingOrder& po) { return po.ticketId == ticketId; });
    if (removed) {
        db_.savePendingOrdersQueue(pendingOrdersQueue_, outError);
        emit pendingQueueChanged();
    }
    return removed;
}

std::optional<Models::Sale> ShopManager::completeSale(const Models::Sale& saleDraft, QString* outError) {
    const auto savedSale = db_.recordSaleTransaction(saleDraft, outError);
    if (!savedSale.has_value()) {
        return std::nullopt;
    }

    // Reload products so LinkedList & BST reflect updated quantities and totalSold popularity
    rebuildProductStructuresFromDb();

    emit productsChanged();
    emit inventoryChanged();
    emit salesChanged();
    emit customersChanged();
    return savedSale;
}

QList<Models::Sale> ShopManager::getSales(const QString& fromIsoDate,
                                          const QString& toIsoDate,
                                          const QString& receiptSearch,
                                          int customerIdFilter,
                                          QString* outError) const {
    return db_.loadSales(fromIsoDate, toIsoDate, receiptSearch, customerIdFilter, outError);
}

std::optional<Models::Sale> ShopManager::getSaleById(int saleId, QString* outError) const {
    return db_.loadSaleById(saleId, outError);
}

QList<Models::Customer> ShopManager::getCustomers(const QString& searchText, QString* outError) const {
    const QList<Models::Customer> all = db_.loadAllCustomers(outError);
    if (searchText.trimmed().isEmpty()) {
        return all;
    }
    QList<Models::Customer> filtered;
    for (const auto& c : all) {
        if (Utils::ArabicUtils::containsArabicNormalized(c.name, searchText) ||
            c.phone.contains(searchText.trimmed(), Qt::CaseInsensitive) ||
            Utils::ArabicUtils::containsArabicNormalized(c.address, searchText)) {
            filtered.append(c);
        }
    }
    return filtered;
}

std::optional<Models::Customer> ShopManager::addCustomer(const Models::Customer& customer, QString* outError) {
    if (customer.name.trimmed().isEmpty()) {
        if (outError) {
            *outError = QStringLiteral("يرجى إدخال اسم العميل.");
        }
        return std::nullopt;
    }
    const auto saved = db_.insertCustomer(customer, outError);
    if (saved.has_value()) {
        emit customersChanged();
    }
    return saved;
}

bool ShopManager::updateCustomer(const Models::Customer& customer, QString* outError) {
    if (customer.name.trimmed().isEmpty()) {
        if (outError) {
            *outError = QStringLiteral("يرجى إدخال اسم العميل.");
        }
        return false;
    }
    if (!db_.updateCustomer(customer, outError)) {
        return false;
    }
    emit customersChanged();
    return true;
}

bool ShopManager::deleteCustomer(int customerId, QString* outError) {
    if (!db_.deleteCustomer(customerId, outError)) {
        return false;
    }
    emit customersChanged();
    return true;
}

QList<Models::InventoryMovement> ShopManager::getInventoryMovements(int limit, QString* outError) const {
    return db_.loadInventoryMovements(limit, outError);
}

Models::DashboardStats ShopManager::getDashboardStats(QString* outError) const {
    return db_.computeDashboardStats(settings_.lowStockThreshold, pendingOrdersCount(), outError);
}

QList<Models::DailyMetric> ShopManager::getDailyReport(const QString& fromIsoDate, const QString& toIsoDate, QString* outError) const {
    return db_.computeDailyReport(fromIsoDate, toIsoDate, outError);
}

QList<Models::MonthlyMetric> ShopManager::getMonthlyReport(QString* outError) const {
    return db_.computeMonthlyReport(outError);
}

QList<Models::TopProductMetric> ShopManager::getTopProductsReport(const QString& fromIsoDate, const QString& toIsoDate, int limit, QString* outError) const {
    return db_.computeTopProductsReport(fromIsoDate, toIsoDate, limit, outError);
}

bool ShopManager::exportReportToCsv(const QString& filePath, const QString& fromIsoDate, const QString& toIsoDate, QString* outError) const {
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (outError) {
            *outError = QStringLiteral("تعذر فتح ملف التصدير للكتابة: ") + file.errorString();
        }
        return false;
    }

    // Write UTF-8 BOM so Microsoft Excel on Windows displays Arabic text cleanly
    const char utf8Bom[] = {'\xEF', '\xBB', '\xBF'};
    file.write(utf8Bom, 3);

    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);

    auto escapeCsv = [](const QString& val) {
        QString s = val;
        s.replace(QLatin1Char('"'), QStringLiteral("\"\""));
        return QLatin1Char('"') + s + QLatin1Char('"');
    };

    out << escapeCsv(QStringLiteral("رقم الفاتورة")) << ","
        << escapeCsv(QStringLiteral("التاريخ والوقت")) << ","
        << escapeCsv(QStringLiteral("العميل")) << ","
        << escapeCsv(QStringLiteral("طريقة الدفع")) << ","
        << escapeCsv(QStringLiteral("عدد الأصناف")) << ","
        << escapeCsv(QStringLiteral("الإجمالي الفرعي")) << ","
        << escapeCsv(QStringLiteral("الخصم")) << ","
        << escapeCsv(QStringLiteral("الإجمالي النهائي")) << ","
        << escapeCsv(QStringLiteral("الربح التقديري")) << "\n";

    const QList<Models::Sale> sales = getSales(fromIsoDate, toIsoDate, QString(), 0, outError);
    for (const auto& s : sales) {
        out << escapeCsv(s.receiptNumber) << ","
            << escapeCsv(Utils::ArabicUtils::formatDisplayDateTime(s.createdAt)) << ","
            << escapeCsv(s.customerName) << ","
            << escapeCsv(s.paymentMethod) << ","
            << s.items.size() << ","
            << QString::number(s.subtotal, 'f', 2) << ","
            << QString::number(s.discount, 'f', 2) << ","
            << QString::number(s.totalAmount, 'f', 2) << ","
            << (s.hasCostData ? QString::number(s.estimatedProfit, 'f', 2) : QStringLiteral("-")) << "\n";
    }

    out << "\n" << escapeCsv(QStringLiteral("أكثر المنتجات مبيعاً")) << "\n";
    out << escapeCsv(QStringLiteral("المنتج")) << ","
        << escapeCsv(QStringLiteral("التصنيف")) << ","
        << escapeCsv(QStringLiteral("الكمية المباعة")) << ","
        << escapeCsv(QStringLiteral("إجمالي المبيعات")) << "\n";

    const QList<Models::TopProductMetric> top = getTopProductsReport(fromIsoDate, toIsoDate, 50, outError);
    for (const auto& tp : top) {
        out << escapeCsv(tp.productName) << ","
            << escapeCsv(tp.category) << ","
            << tp.unitsSold << ","
            << QString::number(tp.revenue, 'f', 2) << "\n";
    }

    return true;
}

bool ShopManager::updateSettings(const Models::ShopSettings& newSettings, QString* outError) {
    if (newSettings.shopName.trimmed().isEmpty()) {
        if (outError) {
            *outError = QStringLiteral("يرجى إدخال اسم المحل.");
        }
        return false;
    }
    if (!db_.saveSettings(newSettings, outError)) {
        return false;
    }
    settings_ = newSettings;
    emit settingsChanged();
    emit productsChanged(); // threshold may affect low-stock badges
    return true;
}

bool ShopManager::backupDatabase(const QString& destPath, QString* outError) {
    return db_.backupDatabase(destPath, outError);
}

bool ShopManager::restoreDatabase(const QString& srcPath, QString* outError) {
    if (!db_.restoreDatabase(srcPath, outError)) {
        return false;
    }
    return loadInitialState(outError);
}

} // namespace FlowerShop::Services
