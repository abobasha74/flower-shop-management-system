#include "ds/BinarySearchTree.hpp"
#include "ds/DynamicArray.hpp"
#include "ds/Queue.hpp"
#include "ds/SearchingAlgorithms.hpp"
#include "ds/SinglyLinkedList.hpp"
#include "ds/SortingAlgorithms.hpp"
#include "ds/Stack.hpp"
#include "services/ShopManager.hpp"
#include "storage/DatabaseManager.hpp"
#include "ui/MainWindow.hpp"
#include "ui/ReceiptDialog.hpp"
#include "utils/ArabicUtils.hpp"
#include "utils/PathUtils.hpp"

#include <QApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFontDatabase>
#include <QImage>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QtTest/QtTest>

using namespace FlowerShop;

class FlowerShopTests : public QObject {
    Q_OBJECT

private slots:
    void testManualSinglyLinkedList();
    void testManualQueue();
    void testManualStack();
    void testManualBinarySearchTree();
    void testManualSortingAlgorithms();
    void testManualSearchingAlgorithms();
    void testInitialDatabaseSeedingAndPersistence();
    void testProductCrudUndoAndImageCopy();
    void testPosSaleInventoryAndReports();
    void testPendingOrdersQueuePersistence();
    void testCustomerManagementAndBackupRestore();
    void testShopCustomizationPersistence();
    void testInvoicePdfFormats();
    void testGuiRtlSmoke();
};

void FlowerShopTests::testManualSinglyLinkedList() {
    DS::SinglyLinkedList<int> list;
    QVERIFY(list.isEmpty());
    list.pushBack(10);
    list.pushBack(20);
    list.pushFront(5);
    QVERIFY(list.insertAt(2, 15));
    QCOMPARE(list.size(), static_cast<std::size_t>(4));
    QCOMPARE(list.at(0), 5);
    QCOMPARE(list.at(1), 10);
    QCOMPARE(list.at(2), 15);
    QCOMPARE(list.at(3), 20);

    QVERIFY(list.updateIf([](int v) { return v == 15; }, [](int& v) { v = 16; }));
    QCOMPARE(list.at(2), 16);

    QVERIFY(list.removeFirstIf([](int v) { return v == 16; }));
    QCOMPARE(list.size(), static_cast<std::size_t>(3));

    DS::SinglyLinkedList<int> copied(list);
    QCOMPARE(copied.size(), static_cast<std::size_t>(3));
    QVERIFY(copied.removeAt(0));
    QCOMPARE(list.size(), static_cast<std::size_t>(3));
}

void FlowerShopTests::testManualQueue() {
    DS::Queue<QString> q;
    QVERIFY(q.isEmpty());
    q.enqueue(QStringLiteral("الطلب الأول"));
    q.enqueue(QStringLiteral("الطلب الثاني"));
    q.enqueue(QStringLiteral("الطلب الثالث"));
    QCOMPARE(q.size(), static_cast<std::size_t>(3));
    QCOMPARE(q.peek(), QStringLiteral("الطلب الأول"));

    QString out;
    QVERIFY(q.dequeue(out));
    QCOMPARE(out, QStringLiteral("الطلب الأول"));
    QVERIFY(q.removeFirstIf([](const QString& s) { return s == QStringLiteral("الطلب الثالث"); }));
    QCOMPARE(q.size(), static_cast<std::size_t>(1));
    QCOMPARE(q.peek(), QStringLiteral("الطلب الثاني"));
}

void FlowerShopTests::testManualStack() {
    DS::Stack<int> st;
    QVERIFY(st.isEmpty());
    st.push(100);
    st.push(200);
    st.push(300);
    QCOMPARE(st.peek(), 300);

    DS::Stack<int> copy(st);
    int topVal = 0;
    QVERIFY(st.pop(topVal));
    QCOMPARE(topVal, 300);
    QCOMPARE(st.peek(), 200);
    QCOMPARE(copy.peek(), 300);
}

void FlowerShopTests::testManualBinarySearchTree() {
    DS::BinarySearchTree<int, QString> bst;
    QVERIFY(bst.insert(50, QStringLiteral("خمسون")));
    QVERIFY(bst.insert(20, QStringLiteral("عشرون")));
    QVERIFY(bst.insert(70, QStringLiteral("سبعون")));
    QVERIFY(bst.insert(60, QStringLiteral("ستون")));
    QVERIFY(bst.insert(80, QStringLiteral("ثمانون")));
    // Update existing key returns false (not new)
    QVERIFY(!bst.insert(50, QStringLiteral("خمسون محدثة")));
    QCOMPARE(*bst.search(50), QStringLiteral("خمسون محدثة"));

    // Remove node with 2 children
    QVERIFY(bst.remove(50));
    QVERIFY(!bst.contains(50));
    QCOMPARE(bst.size(), static_cast<std::size_t>(4));

    QList<int> keys;
    bst.inorderTraversal([&](int k, const QString&) { keys.append(k); });
    QCOMPARE(keys, (QList<int>{20, 60, 70, 80}));
}

void FlowerShopTests::testManualSortingAlgorithms() {
    DS::DynamicArray<Models::Product> arr;
    Models::Product p1; p1.id = 1; p1.name = QStringLiteral("وردة"); p1.price = 250.0; p1.totalSold = 4;
    Models::Product p2; p2.id = 2; p2.name = QStringLiteral("أحمر"); p2.price = 100.0; p2.totalSold = 12;
    Models::Product p3; p3.id = 3; p3.name = QStringLiteral("بلدي"); p3.price = 250.0; p3.totalSold = 9;
    arr.pushBack(p1);
    arr.pushBack(p2);
    arr.pushBack(p3);

    DS::SortingAlgorithms::quickSort(arr, [](const Models::Product& a, const Models::Product& b) {
        return a.price < b.price;
    });
    QCOMPARE(arr[0].price, 100.0);
    QCOMPARE(arr[1].price, 250.0);

    // Merge sort stability test on equal price
    DS::SortingAlgorithms::mergeSort(arr, [](const Models::Product& a, const Models::Product& b) {
        return a.price < b.price;
    });
    QCOMPARE(arr[0].id, 2);
    QCOMPARE(arr[1].id, 1);
    QCOMPARE(arr[2].id, 3);
}

void FlowerShopTests::testManualSearchingAlgorithms() {
    DS::DynamicArray<Models::Product> arr;
    Models::Product p1; p1.id = 10; p1.name = QStringLiteral("بوكيه ورد أحمر");
    Models::Product p2; p2.id = 25; p2.name = QStringLiteral("بوكيه ورد بلدي");
    Models::Product p3; p3.id = 40; p3.name = QStringLiteral("تنسيق ورد طبيعي");
    arr.pushBack(p1);
    arr.pushBack(p2);
    arr.pushBack(p3);

    const int idx = DS::SearchingAlgorithms::binarySearch(arr, 25, [](const Models::Product& p) { return p.id; });
    QCOMPARE(idx, 1);
    QCOMPARE(DS::SearchingAlgorithms::binarySearch(arr, 99, [](const Models::Product& p) { return p.id; }), -1);

    // Arabic normalization (أحمر matches احمر)
    const auto matches = DS::SearchingAlgorithms::linearSearchAll(arr, [](const Models::Product& p) {
        return Utils::ArabicUtils::containsArabicNormalized(p.name, QStringLiteral("احمر"));
    });
    QCOMPARE(matches.size(), static_cast<std::size_t>(1));
    QCOMPARE(matches[0].id, 10);
}

void FlowerShopTests::testInitialDatabaseSeedingAndPersistence() {
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    const QString dbPath = tempDir.filePath(QStringLiteral("test.db"));

    {
        Storage::DatabaseManager db(dbPath, QStringLiteral("conn_seed_1"));
        QString err;
        QVERIFY2(db.initialize(true, &err), qPrintable(err));
        const auto prods = db.loadAllProducts(&err);
        QCOMPARE(prods.size(), 10);
        QCOMPARE(prods.at(0).name, QStringLiteral("بوكيه ورد بلدي"));
        QCOMPARE(prods.at(0).price, 150.0);
        QCOMPARE(prods.at(6).name, QStringLiteral("وردة منفردة"));
        QCOMPARE(prods.at(6).price, 25.0);
    }

    // Reopen and verify persistence without re-seeding duplicates
    {
        Storage::DatabaseManager db(dbPath, QStringLiteral("conn_seed_2"));
        QString err;
        QVERIFY(db.initialize(true, &err));
        QCOMPARE(db.loadAllProducts().size(), 10);
    }
}

void FlowerShopTests::testProductCrudUndoAndImageCopy() {
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());

    // Create sample external PNG image to verify PathUtils::importManagedImage
    const QString externalImg = tempDir.filePath(QStringLiteral("custom_rose.png"));
    QImage img(64, 64, QImage::Format_RGB32);
    img.fill(Qt::red);
    QVERIFY(img.save(externalImg, "PNG"));

    QString copyErr;
    const QString relImg = Utils::PathUtils::importManagedImage(externalImg, tempDir.path(), &copyErr);
    QVERIFY2(!relImg.isEmpty(), qPrintable(copyErr));
    QVERIFY(relImg.startsWith(QStringLiteral("data/images/")));
    QVERIFY(QFile::exists(QDir(tempDir.path()).filePath(relImg)));

    Storage::DatabaseManager db(tempDir.filePath(QStringLiteral("crud.db")), QStringLiteral("conn_crud"));
    QVERIFY(db.initialize(false));

    Services::ShopManager mgr(db, tempDir.path());
    QVERIFY(mgr.loadInitialState());

    Models::Product p;
    p.name = QStringLiteral("بوكيه زفاف ملكي");
    p.category = QStringLiteral("بوكيهات فاخرة");
    p.price = 650.0;
    p.costPrice = 380.0;
    p.quantity = 10;
    p.imagePath = relImg;
    p.available = true;

    QString err;
    QVERIFY2(mgr.addProduct(p, &err), qPrintable(err));
    QCOMPARE(mgr.productsLinkedList().size(), static_cast<std::size_t>(1));

    const auto created = mgr.queryProducts();
    QCOMPARE(created.size(), static_cast<std::size_t>(1));
    const int pid = created[0].id;
    QVERIFY(mgr.findProductByIdBst(pid).has_value());
    QVERIFY(mgr.findProductByIdBinarySearch(pid).has_value());

    // Edit price
    Models::Product edited = created[0];
    edited.price = 700.0;
    QVERIFY(mgr.updateProduct(edited, &err));
    QCOMPARE(mgr.findProductByIdBst(pid)->price, 700.0);

    // Undo Edit via Stack
    QString undone;
    QVERIFY(mgr.undoLastAction(&undone, &err));
    QCOMPARE(mgr.findProductByIdBst(pid)->price, 650.0);

    // Delete & Undo Delete via Stack
    QVERIFY(mgr.deleteProduct(pid, &err));
    QCOMPARE(mgr.productsLinkedList().size(), static_cast<std::size_t>(0));
    QVERIFY(!mgr.findProductByIdBst(pid).has_value());
    QVERIFY(mgr.undoLastAction(&undone, &err));
    QCOMPARE(mgr.productsLinkedList().size(), static_cast<std::size_t>(1));
}

void FlowerShopTests::testPosSaleInventoryAndReports() {
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    Storage::DatabaseManager db(tempDir.filePath(QStringLiteral("pos.db")), QStringLiteral("conn_pos"));
    QVERIFY(db.initialize(false));

    Services::ShopManager mgr(db, tempDir.path());
    QVERIFY(mgr.loadInitialState());

    Models::Product p;
    p.name = QStringLiteral("بوكيه ورد أحمر");
    p.category = QStringLiteral("بوكيهات كلاسيك");
    p.price = 250.0;
    p.costPrice = 140.0;
    p.quantity = 5;
    p.available = true;
    QVERIFY(mgr.addProduct(p));
    const int pid = mgr.queryProducts()[0].id;

    // Attempt over-stock sale (should fail cleanly)
    Models::Sale invalidSale;
    invalidSale.items.append({0, 0, pid, p.name, 10, 250.0, 140.0, 2500.0});
    QString err;
    QVERIFY(!mgr.completeSale(invalidSale, &err).has_value());
    QCOMPARE(mgr.findProductByIdBst(pid)->quantity, 5);

    // Valid sale of 2 units with 50 EGP discount
    Models::Sale validSale;
    validSale.customerName = QStringLiteral("أحمد علي");
    validSale.discount = 50.0;
    validSale.paymentMethod = QStringLiteral("نقدي");
    validSale.items.append({0, 0, pid, p.name, 2, 250.0, 140.0, 500.0});

    const auto completed = mgr.completeSale(validSale, &err);
    QVERIFY2(completed.has_value(), qPrintable(err));
    QVERIFY(completed->receiptNumber.startsWith(QStringLiteral("INV-")));
    QCOMPARE(completed->subtotal, 500.0);
    QCOMPARE(completed->totalAmount, 450.0);
    QCOMPARE(completed->estimatedProfit, (250.0 - 140.0) * 2 - 50.0);
    QCOMPARE(mgr.findProductByIdBst(pid)->quantity, 3);

    const auto stats = mgr.getDashboardStats();
    QCOMPARE(stats.totalOrdersCount, 1);
    QCOMPARE(stats.totalSalesRevenue, 450.0);
    QCOMPARE(stats.totalProfit, 170.0);

    const QString csvPath = tempDir.filePath(QStringLiteral("report.csv"));
    QVERIFY(mgr.exportReportToCsv(csvPath, QString(), QString(), &err));
    QFile f(csvPath);
    QVERIFY(f.open(QIODevice::ReadOnly));
    const QByteArray bytes = f.readAll();
    QVERIFY(bytes.startsWith("\xEF\xBB\xBF")); // UTF-8 BOM for Arabic Excel
    QVERIFY(QString::fromUtf8(bytes).contains(completed->receiptNumber));
}

void FlowerShopTests::testPendingOrdersQueuePersistence() {
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    const QString dbPath = tempDir.filePath(QStringLiteral("queue.db"));

    {
        Storage::DatabaseManager db(dbPath, QStringLiteral("conn_q1"));
        QVERIFY(db.initialize(false));
        Services::ShopManager mgr(db, tempDir.path());
        QVERIFY(mgr.loadInitialState());

        Models::PendingOrder o1;
        o1.customerName = QStringLiteral("عميل 1");
        Models::CartItem c1; c1.productId = 1; c1.productName = QStringLiteral("ورد"); c1.unitPrice = 50.0; c1.quantity = 2;
        o1.items.pushBack(c1);

        Models::PendingOrder o2;
        o2.customerName = QStringLiteral("عميل 2");
        o2.items.pushBack(c1);

        mgr.enqueuePendingOrder(o1);
        mgr.enqueuePendingOrder(o2);
        QCOMPARE(mgr.pendingOrdersCount(), 2);
    }

    // Reopen DB & verify FIFO order persisted
    {
        Storage::DatabaseManager db(dbPath, QStringLiteral("conn_q2"));
        QVERIFY(db.initialize(false));
        Services::ShopManager mgr(db, tempDir.path());
        QVERIFY(mgr.loadInitialState());
        QCOMPARE(mgr.pendingOrdersCount(), 2);

        const auto first = mgr.dequeueNextPendingOrder();
        QVERIFY(first.has_value());
        QCOMPARE(first->customerName, QStringLiteral("عميل 1"));

        const auto second = mgr.dequeueNextPendingOrder();
        QVERIFY(second.has_value());
        QCOMPARE(second->customerName, QStringLiteral("عميل 2"));
    }
}

void FlowerShopTests::testCustomerManagementAndBackupRestore() {
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    const QString dbPath = tempDir.filePath(QStringLiteral("main.db"));
    const QString backupPath = tempDir.filePath(QStringLiteral("backup.db"));

    Storage::DatabaseManager db(dbPath, QStringLiteral("conn_cust"));
    QVERIFY(db.initialize(true));
    Services::ShopManager mgr(db, tempDir.path());
    QVERIFY(mgr.loadInitialState());

    Models::Customer cust;
    cust.name = QStringLiteral("ريم خالد");
    cust.phone = QStringLiteral("01555555555");
    cust.address = QStringLiteral("مدينة نصر");
    const auto savedCust = mgr.addCustomer(cust);
    QVERIFY(savedCust.has_value());

    QString err;
    QVERIFY2(mgr.backupDatabase(backupPath, &err), qPrintable(err));
    QVERIFY(QFile::exists(backupPath));

    QVERIFY(mgr.deleteCustomer(savedCust->id, &err));
    const auto afterDelete = mgr.getCustomers(QStringLiteral("ريم خالد"));
    QVERIFY(afterDelete.isEmpty());

    // Restore backup and verify customer comes back
    QVERIFY2(mgr.restoreDatabase(backupPath, &err), qPrintable(err));
    const auto afterRestore = mgr.getCustomers(QStringLiteral("ريم خالد"));
    QCOMPARE(afterRestore.size(), 1);
}

void FlowerShopTests::testShopCustomizationPersistence() {
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    const QString dbPath = tempDir.filePath(QStringLiteral("customization.db"));

    {
        Storage::DatabaseManager db(dbPath, QStringLiteral("conn_customization_write"));
        QVERIFY(db.initialize(true));
        Services::ShopManager mgr(db, tempDir.path());
        QVERIFY(mgr.loadInitialState());

        Models::ShopSettings settings = mgr.settings();
        settings.shopName = QStringLiteral("محل الورد الملكي");
        settings.shopPhone = QStringLiteral("01200000000");
        settings.shopAddress = QStringLiteral("شارع النيل");
        settings.shopEmail = QStringLiteral("hello@royalflowers.test");
        settings.currency = QStringLiteral("جنيه");
        settings.language = QStringLiteral("ar");
        settings.invoiceFormat = QStringLiteral("A5");
        settings.receiptFormat = QStringLiteral("Thermal80");
        settings.footerMessage = QStringLiteral("شكراً لثقتكم بنا");
        settings.taxEnabled = true;
        settings.taxRate = 14.0;

        QString err;
        QVERIFY2(mgr.updateSettings(settings, &err), qPrintable(err));
    }

    {
        Storage::DatabaseManager db(dbPath, QStringLiteral("conn_customization_read"));
        QVERIFY(db.initialize(false));
        Services::ShopManager mgr(db, tempDir.path());
        QVERIFY(mgr.loadInitialState());

        const Models::ShopSettings settings = mgr.settings();
        QCOMPARE(settings.shopName, QStringLiteral("محل الورد الملكي"));
        QCOMPARE(settings.shopEmail, QStringLiteral("hello@royalflowers.test"));
        QCOMPARE(settings.invoiceFormat, QStringLiteral("A5"));
        QCOMPARE(settings.receiptFormat, QStringLiteral("Thermal80"));
        QCOMPARE(settings.footerMessage, QStringLiteral("شكراً لثقتكم بنا"));
        QVERIFY(settings.taxEnabled);
        QCOMPARE(settings.taxRate, 14.0);
    }
}

void FlowerShopTests::testInvoicePdfFormats() {
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    const QString qaDir = QDir(QStandardPaths::writableLocation(QStandardPaths::TempLocation))
                              .filePath(QStringLiteral("flower-shop-pdf-qa"));
    QDir().mkpath(qaDir);

    Models::Sale sale;
    sale.receiptNumber = QStringLiteral("INV-TEST-0001");
    sale.customerName = QStringLiteral("عميل اختبار Arabic / English");
    sale.paymentMethod = QStringLiteral("نقدي / Card");
    sale.subtotal = 0.0;
    sale.discount = 25.0;
    sale.notes = QStringLiteral("Mixed Arabic and English — عاجل / Express");
    sale.createdAt = QDateTime::currentDateTime().toString(Qt::ISODate);

    for (int i = 1; i <= 18; ++i) {
        Models::SaleItem item;
        item.productName = (i % 2 == 0)
            ? QStringLiteral("Premium Bouquet %1").arg(i)
            : QStringLiteral("باقة ورد عربية رقم %1").arg(i);
        item.quantity = (i % 3) + 1;
        item.unitPrice = 50.0 + i * 12.5;
        item.totalPrice = item.quantity * item.unitPrice;
        sale.subtotal += item.totalPrice;
        sale.items.append(item);
    }
    sale.totalAmount = sale.subtotal - sale.discount;

    Models::ShopSettings settings;
    settings.shopName = QStringLiteral("محل الورد الاحترافي");
    settings.shopPhone = QStringLiteral("+20 10 1234 5678");
    settings.shopAddress = QStringLiteral("القاهرة - القاهرة الجديدة");
    settings.shopEmail = QStringLiteral("sales@royalflowers.test");
    settings.currency = QStringLiteral("ج.م");
    settings.footerMessage = QStringLiteral("شكراً لثقتكم بنا — Thank you");

    const QStringList formats = {
        QStringLiteral("A4"), QStringLiteral("A5"),
        QStringLiteral("Thermal80"), QStringLiteral("Thermal58")
    };
    for (const QString& format : formats) {
        settings.invoiceFormat = format;
        UI::ReceiptDialog dialog(sale, settings, tempDir.path());
        const QString pdfPath = QDir(qaDir).filePath(QStringLiteral("invoice-%1.pdf").arg(format));
        QString err;
        QVERIFY2(dialog.exportPdf(pdfPath, &err), qPrintable(err));
        QFileInfo fi(pdfPath);
        QVERIFY(fi.exists());
        QVERIFY(fi.size() > 1000);
    }

    Models::Sale shortSale = sale;
    shortSale.items = QList<Models::SaleItem>{sale.items.at(0), sale.items.at(1)};
    shortSale.subtotal = shortSale.items.at(0).totalPrice + shortSale.items.at(1).totalPrice;
    shortSale.discount = 25.0;
    shortSale.totalAmount = shortSale.subtotal - shortSale.discount;

    for (const QString& format : {QStringLiteral("A4"), QStringLiteral("A5")}) {
        settings.invoiceFormat = format;
        UI::ReceiptDialog dialog(shortSale, settings, tempDir.path());
        const QString pdfPath = QDir(qaDir).filePath(QStringLiteral("invoice-short-%1.pdf").arg(format));
        QString err;
        QVERIFY2(dialog.exportPdf(pdfPath, &err), qPrintable(err));
        QFileInfo fi(pdfPath);
        QVERIFY(fi.exists());
        QVERIFY(fi.size() > 1000);
    }
}

void FlowerShopTests::testGuiRtlSmoke() {
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    qApp->setLayoutDirection(Qt::RightToLeft);

    Storage::DatabaseManager db(tempDir.filePath(QStringLiteral("gui.db")), QStringLiteral("conn_gui"));
    QVERIFY(db.initialize(true));
    Services::ShopManager mgr(db, Utils::PathUtils::resolveAppRoot());
    QVERIFY(mgr.loadInitialState());

    UI::MainWindow win(mgr);
    win.show();
    QVERIFY(QTest::qWaitForWindowExposed(&win));
    QCOMPARE(win.layoutDirection(), Qt::RightToLeft);

    for (int page = 0; page < 8; ++page) {
        win.navigateTo(page);
        QApplication::processEvents();
    }
    win.close();
}

int main(int argc, char* argv[]) {
    Q_INIT_RESOURCE(resources);
    QApplication app(argc, argv);
    app.setStyle(QStringLiteral("Fusion"));
    app.setLayoutDirection(Qt::RightToLeft);

    const int fontId = QFontDatabase::addApplicationFont(QStringLiteral(":/fonts/Cairo.ttf"));
    if (fontId >= 0) {
        const QStringList families = QFontDatabase::applicationFontFamilies(fontId);
        if (!families.isEmpty()) {
            app.setFont(QFont(families.first(), 10));
        }
    }

    FlowerShopTests testObject;
    return QTest::qExec(&testObject, argc, argv);
}
#include "test_flower_shop.moc"
