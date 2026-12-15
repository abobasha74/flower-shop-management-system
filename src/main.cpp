#include "services/ShopManager.hpp"
#include "storage/DatabaseManager.hpp"
#include "ui/MainWindow.hpp"
#include "ui/ReceiptDialog.hpp"
#include "ui/UiHelpers.hpp"
#include "utils/PathUtils.hpp"

#include <QApplication>
#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QFileInfo>
#include <QFont>
#include <QFontDatabase>
#include <QImage>
#include <QImageWriter>
#include <QResource>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QTextStream>
#include <QTimer>
#include <QTranslator>

#include <memory>

namespace {

struct ScreenshotOptions {
    bool enabled = false;
    QString outputDirectory;
};

bool parseScreenshotOptions(const QStringList& arguments,
                            ScreenshotOptions* options,
                            QString* outError) {
    for (int i = 1; i < arguments.size(); ++i) {
        if (arguments.at(i) != QStringLiteral("--screenshots")) {
            continue;
        }
        if (options->enabled || i + 1 >= arguments.size() || arguments.at(i + 1).startsWith(QLatin1Char('-'))) {
            if (outError) {
                *outError = QStringLiteral("Usage: FlowerShopSystem.exe --screenshots <output_dir>");
            }
            return false;
        }
        options->enabled = true;
        options->outputDirectory = QDir::cleanPath(QFileInfo(arguments.at(++i)).absoluteFilePath());
    }
    return true;
}

void loadEmbeddedArabicFonts(QApplication& app) {
    const QStringList fontPaths = {
        QStringLiteral(":/fonts/Tajawal-Regular.ttf"),
        QStringLiteral(":/fonts/Tajawal-Medium.ttf"),
        QStringLiteral(":/fonts/Tajawal-Bold.ttf"),
        QStringLiteral(":/fonts/Tajawal-ExtraBold.ttf"),
        QStringLiteral(":/fonts/Cairo.ttf")
    };

    QString chosenFamily;
    for (const QString& path : fontPaths) {
        const int id = QFontDatabase::addApplicationFont(path);
        if (id >= 0 && chosenFamily.isEmpty()) {
            const QStringList families = QFontDatabase::applicationFontFamilies(id);
            if (!families.isEmpty()) {
                chosenFamily = families.first();
            }
        }
    }

    if (chosenFamily.isEmpty()) {
        chosenFamily = QStringLiteral("Cairo");
    }

    QFont appFont(chosenFamily, 10);
    appFont.setStyleStrategy(QFont::PreferAntialias);
    app.setFont(appFont);
}

void applyStylesheet(QApplication& app) {
    Q_UNUSED(app);
    FlowerShop::UI::UiHelpers::applySavedTheme(
        FlowerShop::UI::UiHelpers::savedThemeKey(),
        FlowerShop::UI::UiHelpers::savedFontPointSize());
}

bool seedScreenshotData(FlowerShop::Services::ShopManager& manager,
                        const QSqlDatabase& database,
                        QString* outError) {
    const auto productArray = manager.queryProducts();
    if (productArray.size() != 10) {
        if (outError) {
            *outError = QStringLiteral("Screenshot mode expected the ten bundled demo products.");
        }
        return false;
    }

    QList<FlowerShop::Models::Product> products;
    products.reserve(static_cast<int>(productArray.size()));
    for (std::size_t i = 0; i < productArray.size(); ++i) {
        products.append(productArray[i]);
    }

    QList<FlowerShop::Models::Customer> customers = manager.getCustomers(QString(), outError);
    if (customers.size() != 3) {
        if (outError && outError->isEmpty()) {
            *outError = QStringLiteral("Screenshot mode expected the three bundled demo customers.");
        }
        return false;
    }

    const QStringList demoPhones = {
        QStringLiteral("010-XXX-0001"),
        QStringLiteral("010-XXX-0002"),
        QStringLiteral("010-XXX-0003")
    };
    for (int i = 0; i < customers.size(); ++i) {
        customers[i].phone = demoPhones.at(i);
        if (!manager.updateCustomer(customers.at(i), outError)) {
            return false;
        }
    }

    const QStringList demoNames = {
        QStringLiteral("ليلى الورد"),
        QStringLiteral("عمر البستان"),
        QStringLiteral("مريم زهران"),
        QStringLiteral("ياسمين ربيع"),
        QStringLiteral("آدم زهرة")
    };
    for (int i = 0; i < demoNames.size(); ++i) {
        FlowerShop::Models::Customer customer;
        customer.name = demoNames.at(i);
        customer.phone = QStringLiteral("010-XXX-%1").arg(i + 4, 4, 10, QLatin1Char('0'));
        customer.address = QStringLiteral("منطقة تجريبية %1").arg(i + 1);
        customer.notes = QStringLiteral("بيانات عرض تجريبية");
        const auto saved = manager.addCustomer(customer, outError);
        if (!saved.has_value()) {
            return false;
        }
        customers.append(*saved);
    }

    for (const auto& product : products) {
        if (!manager.adjustStock(product.id, 100, QStringLiteral("تجهيز عرض"), QStringLiteral("بيانات تجريبية"), outError)) {
            return false;
        }
    }

    const QDate today = QDate::currentDate();
    const QStringList paymentMethods = {
        QStringLiteral("نقدي"),
        QStringLiteral("بطاقة بنكية"),
        QStringLiteral("إنستاباي")
    };
    for (int daysAgo = 4; daysAgo < 30; ++daysAgo) {
        const QDate saleDate = today.addDays(-daysAgo);
        const int saleIndex = daysAgo - 4;
        FlowerShop::Models::Sale sale;
        sale.receiptNumber = QStringLiteral("INV-%1-0001").arg(saleDate.toString(QStringLiteral("yyyyMMdd")));
        sale.customerId = customers.at(saleIndex % customers.size()).id;
        sale.customerName = customers.at(saleIndex % customers.size()).name;
        sale.paymentMethod = paymentMethods.at(saleIndex % paymentMethods.size());
        sale.discount = saleIndex % 4 == 0 ? 25.0 : 0.0;
        sale.notes = QStringLiteral("طلب تجريبي");

        const int firstProduct = saleIndex % products.size();
        const int secondProduct = (saleIndex + 3) % products.size();
        const QList<int> productIndexes = {firstProduct, secondProduct};
        for (int itemIndex = 0; itemIndex < productIndexes.size(); ++itemIndex) {
            const auto& product = products.at(productIndexes.at(itemIndex));
            FlowerShop::Models::SaleItem item;
            item.productId = product.id;
            item.productName = product.name;
            item.quantity = (saleIndex + itemIndex) % 3 == 0 ? 2 : 1;
            item.unitPrice = product.price;
            item.unitCost = product.costPrice;
            item.totalPrice = item.unitPrice * item.quantity;
            sale.items.append(item);
        }

        const auto savedSale = manager.completeSale(sale, outError);
        if (!savedSale.has_value()) {
            return false;
        }

        QSqlQuery dateQuery(database);
        dateQuery.prepare(QStringLiteral("UPDATE sales SET created_at = :createdAt WHERE id = :id"));
        dateQuery.bindValue(QStringLiteral(":createdAt"),
                            QDateTime(saleDate, QTime(13 + saleIndex % 7, 20)).toString(Qt::ISODate));
        dateQuery.bindValue(QStringLiteral(":id"), savedSale->id);
        if (!dateQuery.exec()) {
            if (outError) {
                *outError = dateQuery.lastError().text();
            }
            return false;
        }
    }

    if (!manager.adjustStock(products.at(5).id, 2, QStringLiteral("تعديل مخزون"), QStringLiteral("عرض تجريبي: مخزون منخفض"), outError) ||
        !manager.adjustStock(products.at(8).id, 0, QStringLiteral("نفاد مخزون"), QStringLiteral("عرض تجريبي: نفد المخزون"), outError)) {
        return false;
    }

    if (!manager.loadInitialState(outError)) {
        return false;
    }

    const QString fromDate = today.addDays(-29).toString(Qt::ISODate);
    const QString toDate = today.toString(Qt::ISODate);
    const auto sales = manager.getSales(fromDate, toDate, QString(), 0, outError);
    if (sales.size() != 30 || customers.size() != 8) {
        if (outError) {
            *outError = QStringLiteral("Screenshot demo data did not contain exactly 8 customers and 30 sales in the last 30 days.");
        }
        return false;
    }
    return true;
}

void waitForPaint(QWidget* widget) {
    if (widget) {
        widget->ensurePolished();
    }
    QCoreApplication::processEvents(QEventLoop::AllEvents, 100);
    QEventLoop waitLoop;
    QTimer::singleShot(300, &waitLoop, &QEventLoop::quit);
    waitLoop.exec();
    QCoreApplication::processEvents(QEventLoop::AllEvents, 100);
}

bool saveScreenshot(QWidget* widget, const QString& filePath, QString* outError) {
    if (!widget || !widget->isVisible()) {
        if (outError) {
            *outError = QStringLiteral("The requested screenshot window is not visible.");
        }
        return false;
    }

    const QImage captured = widget->grab().toImage();
    if (captured.isNull()) {
        if (outError) {
            *outError = QStringLiteral("Qt returned an empty screenshot image.");
        }
        return false;
    }

    QImageWriter writer(filePath, "png");
    writer.setCompression(9);
    writer.setOptimizedWrite(true);
    if (!writer.write(captured.convertToFormat(QImage::Format_RGB888))) {
        if (outError) {
            *outError = writer.errorString();
        }
        return false;
    }
    return true;
}

bool captureScreenshots(FlowerShop::UI::MainWindow& window,
                        FlowerShop::Services::ShopManager& manager,
                        const QString& outputDirectory,
                        QString* outError) {
    if (!QDir().mkpath(outputDirectory)) {
        if (outError) {
            *outError = QStringLiteral("Could not create screenshot output directory: ") + outputDirectory;
        }
        return false;
    }

    const QStringList pageNames = {
        QStringLiteral("01-dashboard.png"),
        QStringLiteral("02-products.png"),
        QStringLiteral("03-pos.png"),
        QStringLiteral("04-inventory.png"),
        QStringLiteral("05-customers.png"),
        QStringLiteral("06-sales-history.png"),
        QStringLiteral("07-reports.png"),
        QStringLiteral("08-settings.png")
    };

    for (int pageIndex = 0; pageIndex < pageNames.size(); ++pageIndex) {
        QTextStream(stderr) << "Capturing " << pageNames.at(pageIndex) << Qt::endl;
        window.navigateTo(pageIndex);
        if (pageIndex == 2) {
            auto* posPage = window.findChild<FlowerShop::UI::PosPage*>();
            const auto products = manager.queryProducts(QString(), QString(),
                                                        FlowerShop::Services::StockFilter::AvailableOnly);
            if (!posPage || products.size() < 3) {
                if (outError) {
                    *outError = QStringLiteral("Could not prepare the POS screenshot cart.");
                }
                return false;
            }
            for (int i = 0; i < 3; ++i) {
                posPage->onAddProductToCart(products[static_cast<std::size_t>(i)].id);
            }
            QEventLoop toastWait;
            QTimer::singleShot(3000, &toastWait, &QEventLoop::quit);
            toastWait.exec();
        }
        waitForPaint(&window);
        if (!saveScreenshot(&window, QDir(outputDirectory).filePath(pageNames.at(pageIndex)), outError)) {
            return false;
        }
        QTextStream(stderr) << "Saved " << pageNames.at(pageIndex) << Qt::endl;
    }

    const auto sales = manager.getSales();
    if (sales.isEmpty()) {
        if (outError) {
            *outError = QStringLiteral("No demo sales are available for the invoice screenshot.");
        }
        return false;
    }
    FlowerShop::UI::ReceiptDialog invoice(sales.first(), manager.settings(), manager.appRoot(), &window);
    invoice.resize(1100, 800);
    invoice.show();
    waitForPaint(&invoice);
    QTextStream(stderr) << "Capturing 09-invoice.png" << Qt::endl;
    const bool saved = saveScreenshot(&invoice,
                                      QDir(outputDirectory).filePath(QStringLiteral("09-invoice.png")),
                                      outError);
    invoice.close();
    return saved;
}

} // namespace

int main(int argc, char* argv[]) {
    Q_INIT_RESOURCE(resources);

    QApplication app(argc, argv);
    app.setStyle(QStringLiteral("Fusion"));
    app.setApplicationName(QStringLiteral("FlowerShopManagementSystem"));
    app.setApplicationVersion(QStringLiteral("2.0.0"));
    app.setOrganizationName(QStringLiteral("FlowerBoutique"));

    // فرض الاتجاه من اليمين إلى اليسار لكامل التطبيق العربي
    app.setLayoutDirection(Qt::RightToLeft);

    ScreenshotOptions screenshotOptions;
    QString err;
    if (!parseScreenshotOptions(app.arguments(), &screenshotOptions, &err)) {
        QTextStream(stderr) << err << Qt::endl;
        return 2;
    }

    loadEmbeddedArabicFonts(app);
    applyStylesheet(app);

    const QString appRoot = FlowerShop::Utils::PathUtils::resolveAppRoot();

    std::unique_ptr<QTemporaryDir> screenshotDataDirectory;
    QString dbPath;
    const QString connectionName = screenshotOptions.enabled
                                       ? QStringLiteral("flower_shop_screenshots")
                                       : QStringLiteral("flower_shop_conn");
    if (screenshotOptions.enabled) {
        screenshotDataDirectory = std::make_unique<QTemporaryDir>(
            QDir(QDir::tempPath()).filePath(QStringLiteral("flower-shop-screenshots-XXXXXX")));
        if (!screenshotDataDirectory->isValid()) {
            QTextStream(stderr) << "Could not create a temporary screenshot data directory." << Qt::endl;
            return 1;
        }
        dbPath = screenshotDataDirectory->filePath(QStringLiteral("flower_shop.db"));
    } else {
        dbPath = QDir(appRoot).filePath(QStringLiteral("data/flower_shop.db"));
    }

    FlowerShop::Storage::DatabaseManager dbManager(dbPath, connectionName);
    if (!dbManager.initialize(true, &err)) {
        if (screenshotOptions.enabled) {
            QTextStream(stderr) << "Could not initialize screenshot database: " << err << Qt::endl;
            return 1;
        }
        FlowerShop::UI::UiHelpers::showErrorArabic(
            nullptr,
            QStringLiteral("خطأ في قاعدة البيانات"),
            QStringLiteral("تعذر تهيئة قاعدة بيانات التطبيق:\n") + err);
        return 1;
    }

    FlowerShop::Services::ShopManager manager(dbManager, appRoot);
    if (!manager.loadInitialState(&err)) {
        if (screenshotOptions.enabled) {
            QTextStream(stderr) << "Could not load screenshot database: " << err << Qt::endl;
            return 1;
        }
        FlowerShop::UI::UiHelpers::showErrorArabic(
            nullptr,
            QStringLiteral("خطأ في تحميل البيانات"),
            QStringLiteral("تعذر تحميل بيانات المحل:\n") + err);
        return 1;
    }

    if (screenshotOptions.enabled &&
        !seedScreenshotData(manager, QSqlDatabase::database(connectionName), &err)) {
        QTextStream(stderr) << "Could not seed screenshot data: " << err << Qt::endl;
        return 1;
    }

    FlowerShop::UI::MainWindow window(manager);
    if (screenshotOptions.enabled) {
        window.resize(1440, 900);
        window.show();
        int screenshotResult = 1;
        QTimer::singleShot(0, &app, [&]() {
            QString captureError;
            if (captureScreenshots(window, manager, screenshotOptions.outputDirectory, &captureError)) {
                screenshotResult = 0;
            } else {
                QTextStream(stderr) << "Screenshot capture failed: " << captureError << Qt::endl;
            }
            app.quit();
        });
        app.exec();
        return screenshotResult;
    }

    window.show();

    return app.exec();
}
