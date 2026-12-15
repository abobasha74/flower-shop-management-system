#include "storage/DatabaseManager.hpp"
#include "utils/ArabicUtils.hpp"

#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>
#include <algorithm>

namespace FlowerShop::Storage {

namespace {

bool execQuery(QSqlQuery& query, const QString& sql, QString* outError) {
    if (!query.exec(sql)) {
        if (outError) {
            *outError = query.lastError().text();
        }
        return false;
    }
    return true;
}

bool execPrepared(QSqlQuery& query, QString* outError) {
    if (!query.exec()) {
        if (outError) {
            *outError = query.lastError().text();
        }
        return false;
    }
    return true;
}

} // namespace

DatabaseManager::DatabaseManager(const QString& dbPath, const QString& connectionName)
    : dbPath_(dbPath), connectionName_(connectionName) {}

DatabaseManager::~DatabaseManager() {
    close();
}

QSqlDatabase DatabaseManager::database() const {
    return QSqlDatabase::database(connectionName_);
}

bool DatabaseManager::isOpen() const {
    const QSqlDatabase db = database();
    return db.isValid() && db.isOpen();
}

void DatabaseManager::close() {
    if (QSqlDatabase::contains(connectionName_)) {
        {
            QSqlDatabase db = QSqlDatabase::database(connectionName_, false);
            if (db.isOpen()) {
                db.close();
            }
        }
        QSqlDatabase::removeDatabase(connectionName_);
    }
}

bool DatabaseManager::initialize(bool seedDefaultsIfEmpty, QString* outError) {
    close();

    QFileInfo fi(dbPath_);
    if (!fi.dir().exists()) {
        if (!fi.dir().mkpath(QStringLiteral("."))) {
            if (outError) {
                *outError = QStringLiteral("تعذر إنشاء مجلد قاعدة البيانات.");
            }
            return false;
        }
    }

    QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), connectionName_);
    db.setDatabaseName(dbPath_);
    if (!db.open()) {
        if (outError) {
            *outError = QStringLiteral("تعذر فتح قاعدة البيانات: ") + db.lastError().text();
        }
        return false;
    }

    {
        QSqlQuery pragma(db);
        pragma.exec(QStringLiteral("PRAGMA foreign_keys = ON;"));
        pragma.exec(QStringLiteral("PRAGMA journal_mode = WAL;"));
    }

    if (!createTables(outError)) {
        return false;
    }

    if (seedDefaultsIfEmpty) {
        bool shouldSeed = false;
        {
            QSqlQuery countQuery(db);
            if (!execQuery(countQuery, QStringLiteral("SELECT COUNT(*) FROM products"), outError)) {
                return false;
            }
            if (countQuery.next() && countQuery.value(0).toInt() == 0) {
                shouldSeed = true;
            }
        } // Ensure countQuery is finalized and released before starting seed transaction
        if (shouldSeed) {
            if (!seedInitialData(outError)) {
                return false;
            }
        }
    }

    return true;
}

bool DatabaseManager::createTables(QString* outError) {
    QSqlDatabase db = database();

    const QStringList statements = {
        QStringLiteral(R"SQL(
            CREATE TABLE IF NOT EXISTS products (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                name TEXT NOT NULL,
                category TEXT NOT NULL,
                description TEXT DEFAULT '',
                price REAL NOT NULL CHECK(price >= 0),
                cost_price REAL NULL,
                quantity INTEGER NOT NULL DEFAULT 0 CHECK(quantity >= 0),
                image_path TEXT DEFAULT '',
                available INTEGER NOT NULL DEFAULT 1,
                created_at TEXT NOT NULL,
                updated_at TEXT NOT NULL
            );
        )SQL"),
        QStringLiteral(R"SQL(
            CREATE TABLE IF NOT EXISTS customers (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                name TEXT NOT NULL,
                phone TEXT DEFAULT '',
                address TEXT DEFAULT '',
                notes TEXT DEFAULT '',
                created_at TEXT NOT NULL
            );
        )SQL"),
        QStringLiteral(R"SQL(
            CREATE TABLE IF NOT EXISTS sales (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                receipt_number TEXT NOT NULL UNIQUE,
                customer_id INTEGER NULL,
                customer_name TEXT NOT NULL DEFAULT 'عميل نقدي',
                subtotal REAL NOT NULL DEFAULT 0,
                discount REAL NOT NULL DEFAULT 0,
                total_amount REAL NOT NULL DEFAULT 0,
                estimated_profit REAL NOT NULL DEFAULT 0,
                has_cost_data INTEGER NOT NULL DEFAULT 0,
                payment_method TEXT NOT NULL DEFAULT 'نقدي',
                notes TEXT DEFAULT '',
                created_at TEXT NOT NULL,
                FOREIGN KEY(customer_id) REFERENCES customers(id) ON DELETE SET NULL
            );
        )SQL"),
        QStringLiteral(R"SQL(
            CREATE TABLE IF NOT EXISTS sale_items (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                sale_id INTEGER NOT NULL,
                product_id INTEGER NULL,
                product_name TEXT NOT NULL,
                quantity INTEGER NOT NULL CHECK(quantity > 0),
                unit_price REAL NOT NULL,
                unit_cost REAL NULL,
                total_price REAL NOT NULL,
                FOREIGN KEY(sale_id) REFERENCES sales(id) ON DELETE CASCADE,
                FOREIGN KEY(product_id) REFERENCES products(id) ON DELETE SET NULL
            );
        )SQL"),
        QStringLiteral(R"SQL(
            CREATE TABLE IF NOT EXISTS inventory_movements (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                product_id INTEGER NULL,
                product_name TEXT NOT NULL,
                movement_type TEXT NOT NULL,
                quantity_change INTEGER NOT NULL,
                previous_quantity INTEGER NOT NULL,
                new_quantity INTEGER NOT NULL,
                note TEXT DEFAULT '',
                created_at TEXT NOT NULL,
                FOREIGN KEY(product_id) REFERENCES products(id) ON DELETE SET NULL
            );
        )SQL"),
        QStringLiteral(R"SQL(
            CREATE TABLE IF NOT EXISTS pending_orders (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                ticket_id INTEGER NOT NULL,
                customer_id INTEGER NOT NULL DEFAULT 0,
                customer_name TEXT NOT NULL DEFAULT 'عميل نقدي',
                discount REAL NOT NULL DEFAULT 0,
                payment_method TEXT NOT NULL DEFAULT 'نقدي',
                notes TEXT DEFAULT '',
                items_json TEXT NOT NULL,
                created_at TEXT NOT NULL
            );
        )SQL"),
        QStringLiteral(R"SQL(
            CREATE TABLE IF NOT EXISTS shop_settings (
                id INTEGER PRIMARY KEY CHECK(id = 1),
                shop_name TEXT NOT NULL,
                shop_phone TEXT NOT NULL,
                shop_address TEXT NOT NULL,
                shop_logo_path TEXT NOT NULL,
                currency TEXT NOT NULL,
                low_stock_threshold INTEGER NOT NULL DEFAULT 5,
                shop_email TEXT NOT NULL DEFAULT '',
                language TEXT NOT NULL DEFAULT 'ar',
                invoice_format TEXT NOT NULL DEFAULT 'A4',
                receipt_format TEXT NOT NULL DEFAULT 'A4',
                footer_message TEXT NOT NULL DEFAULT 'شكراً لتعاملكم معنا • زهورنا تُسعد يومكم',
                theme_color TEXT NOT NULL DEFAULT '#657A62',
                tax_enabled INTEGER NOT NULL DEFAULT 0,
                tax_rate REAL NOT NULL DEFAULT 0
            );
        )SQL"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_sales_created_at ON sales(created_at);"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_sale_items_sale_id ON sale_items(sale_id);"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_sale_items_product_id ON sale_items(product_id);"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_inv_created_at ON inventory_movements(created_at);")
    };

    {
        QSqlQuery q(db);
        for (const QString& sql : statements) {
            if (!execQuery(q, sql, outError)) {
                return false;
            }
        }
    }

    struct SettingColumnMigration {
        QString name;
        QString definition;
    };
    const QList<SettingColumnMigration> settingColumns = {
        {QStringLiteral("shop_email"), QStringLiteral("TEXT NOT NULL DEFAULT ''")},
        {QStringLiteral("language"), QStringLiteral("TEXT NOT NULL DEFAULT 'ar'")},
        {QStringLiteral("invoice_format"), QStringLiteral("TEXT NOT NULL DEFAULT 'A4'")},
        {QStringLiteral("receipt_format"), QStringLiteral("TEXT NOT NULL DEFAULT 'A4'")},
        {QStringLiteral("footer_message"), QStringLiteral("TEXT NOT NULL DEFAULT 'شكراً لتعاملكم معنا • زهورنا تُسعد يومكم'")},
        {QStringLiteral("theme_color"), QStringLiteral("TEXT NOT NULL DEFAULT '#657A62'")},
        {QStringLiteral("tax_enabled"), QStringLiteral("INTEGER NOT NULL DEFAULT 0")},
        {QStringLiteral("tax_rate"), QStringLiteral("REAL NOT NULL DEFAULT 0")}
    };
    QSqlQuery pragma(db);
    if (!execQuery(pragma, QStringLiteral("PRAGMA table_info(shop_settings)"), outError)) {
        return false;
    }
    QSet<QString> existingColumns;
    while (pragma.next()) {
        existingColumns.insert(pragma.value(1).toString());
    }
    for (const auto& migration : settingColumns) {
        if (existingColumns.contains(migration.name)) {
            continue;
        }
        QSqlQuery alter(db);
        const QString statement = QStringLiteral("ALTER TABLE shop_settings ADD COLUMN %1 %2")
                                      .arg(migration.name, migration.definition);
        if (!execQuery(alter, statement, outError)) {
            return false;
        }
    }

    // Ensure default settings row exists
    bool needDefaultSettings = false;
    {
        QSqlQuery settingsCheck(db);
        if (!execQuery(settingsCheck, QStringLiteral("SELECT COUNT(*) FROM shop_settings WHERE id = 1"), outError)) {
            return false;
        }
        if (settingsCheck.next() && settingsCheck.value(0).toInt() == 0) {
            needDefaultSettings = true;
        }
    }
    if (needDefaultSettings) {
        Models::ShopSettings defaults;
        if (!saveSettings(defaults, outError)) {
            return false;
        }
    }

    return true;
}

bool DatabaseManager::seedInitialData(QString* outError) {
    QSqlDatabase db = database();
    if (!db.transaction()) {
        if (outError) {
            *outError = db.lastError().text();
        }
        return false;
    }

    const QString nowIso = Utils::ArabicUtils::currentIsoTimestamp();
    bool seededOk = false;
    {
        struct SeedProd {
            QString name;
            QString category;
            QString description;
            double price;
            double cost;
            int qty;
            QString img;
        };

        const QList<SeedProd> seedProducts = {
            {QStringLiteral("بوكيه ورد بلدي"), QStringLiteral("بوكيهات كلاسيك"),
             QStringLiteral("باقة ورد بلدي طبيعي بدرجات الوردي الهادئ ملفوفة بورق كرافت أنيق وشريط ستان."),
             150.0, 85.0, 18, QStringLiteral("assets/products/bouquet_baladi.jpg")},
            {QStringLiteral("بوكيه ورد أحمر"), QStringLiteral("بوكيهات كلاسيك"),
             QStringLiteral("باقة رومانسية فاخرة من الورد الأحمر المخملي بتغليف عصري راقٍ."),
             250.0, 140.0, 12, QStringLiteral("assets/products/bouquet_red.jpg")},
            {QStringLiteral("بوكيه ورد أبيض"), QStringLiteral("بوكيهات كلاسيك"),
             QStringLiteral("تشكيلة نقية من الورد الأبيض مع أوراق الأوكالبتوس العطرية."),
             220.0, 125.0, 10, QStringLiteral("assets/products/bouquet_white.jpg")},
            {QStringLiteral("بوكيه ميكس"), QStringLiteral("تنسيقات موسمية"),
             QStringLiteral("مزيج حيوي مبهج من الورود الملونة والقرنفل وأغصان الزينة الخضراء."),
             300.0, 175.0, 8, QStringLiteral("assets/products/bouquet_mix.jpg")},
            {QStringLiteral("بوكيه صغير"), QStringLiteral("بوكيهات هدايا"),
             QStringLiteral("باقة ميني لطيفة مثالية للهدايا السريعة والمفاجآت اليومية."),
             100.0, 55.0, 22, QStringLiteral("assets/products/bouquet_small.jpg")},
            {QStringLiteral("بوكيه فاخر"), QStringLiteral("بوكيهات فاخرة"),
             QStringLiteral("تنسيق ملكي فاخر بمجموعة مختارة من أرقى الورود للمناسبات الخاصة."),
             450.0, 270.0, 3, QStringLiteral("assets/products/bouquet_luxury.jpg")},
            {QStringLiteral("وردة منفردة"), QStringLiteral("ورد منفرد"),
             QStringLiteral("وردة حمراء طبيعية طويلة الساق مغلفة بشريط أنيق للإهداء السريع."),
             25.0, 12.0, 40, QStringLiteral("assets/products/single_rose.jpg")},
            {QStringLiteral("بوكيه جوري"), QStringLiteral("بوكيهات كلاسيك"),
             QStringLiteral("باقة ورد جوري عطري غني بالألوان الوردية والزاهية."),
             280.0, 160.0, 14, QStringLiteral("assets/products/bouquet_damask.jpg")},
            {QStringLiteral("بوكيه عيد ميلاد"), QStringLiteral("مناسبات وأعياد"),
             QStringLiteral("باقة احتفالية مشرقة مصممة خصيصاً لأعياد الميلاد والتهاني السعيدة."),
             350.0, 200.0, 4, QStringLiteral("assets/products/bouquet_birthday.jpg")},
            {QStringLiteral("تنسيق ورد طبيعي"), QStringLiteral("تنسيقات فازات"),
             QStringLiteral("تنسيق فني متكامل في فازة أنيقة يجمع بين الورود الطبيعية والأوراق الخضراء."),
             400.0, 230.0, 7, QStringLiteral("assets/products/natural_arrangement.jpg")}
        };

        QList<int> insertedProductIds;
        QSqlQuery insProd(db);
        insProd.prepare(QStringLiteral(R"SQL(
            INSERT INTO products (name, category, description, price, cost_price, quantity, image_path, available, created_at, updated_at)
            VALUES (:name, :cat, :desc, :price, :cost, :qty, :img, 1, :ca, :ua)
        )SQL"));

        QSqlQuery insInv(db);
        insInv.prepare(QStringLiteral(R"SQL(
            INSERT INTO inventory_movements (product_id, product_name, movement_type, quantity_change, previous_quantity, new_quantity, note, created_at)
            VALUES (:pid, :pname, :mtype, :qchg, :prevq, :newq, :note, :ca)
        )SQL"));

        bool stepFailed = false;
        for (const auto& sp : seedProducts) {
            insProd.bindValue(QStringLiteral(":name"), sp.name);
            insProd.bindValue(QStringLiteral(":cat"), sp.category);
            insProd.bindValue(QStringLiteral(":desc"), sp.description);
            insProd.bindValue(QStringLiteral(":price"), sp.price);
            insProd.bindValue(QStringLiteral(":cost"), sp.cost);
            insProd.bindValue(QStringLiteral(":qty"), sp.qty);
            insProd.bindValue(QStringLiteral(":img"), sp.img);
            insProd.bindValue(QStringLiteral(":ca"), nowIso);
            insProd.bindValue(QStringLiteral(":ua"), nowIso);
            if (!execPrepared(insProd, outError)) {
                stepFailed = true;
                break;
            }
            const int pid = insProd.lastInsertId().toInt();
            insertedProductIds.append(pid);

            insInv.bindValue(QStringLiteral(":pid"), pid);
            insInv.bindValue(QStringLiteral(":pname"), sp.name);
            insInv.bindValue(QStringLiteral(":mtype"), QStringLiteral("توريد افتتاحي"));
            insInv.bindValue(QStringLiteral(":qchg"), sp.qty);
            insInv.bindValue(QStringLiteral(":prevq"), 0);
            insInv.bindValue(QStringLiteral(":newq"), sp.qty);
            insInv.bindValue(QStringLiteral(":note"), QStringLiteral("الرصيد الابتدائي للمتجر"));
            insInv.bindValue(QStringLiteral(":ca"), QDateTime::currentDateTime().addDays(-5).toString(Qt::ISODate));
            if (!execPrepared(insInv, outError)) {
                stepFailed = true;
                break;
            }
        }

        // Seed initial customers
        struct SeedCust {
            QString name;
            QString phone;
            QString address;
            QString notes;
        };
        const QList<SeedCust> seedCustomers = {
            {QStringLiteral("سارة محمود أحمد"), QString(), QStringLiteral("المعادي، القاهرة"), QStringLiteral("تفضل تغليف الورق الكريمي")},
            {QStringLiteral("كريم طارق حسن"), QString(), QStringLiteral("الزمالك، القاهرة"), QStringLiteral("عميل دائم لطلبات المناسبات")},
            {QStringLiteral("ندى علي إبراهيم"), QString(), QStringLiteral("الشيخ زايد، الجيزة"), QStringLiteral("تفضل الورد الأبيض والجوري")}
        };

        QList<int> customerIds;
        if (!stepFailed) {
            QSqlQuery insCust(db);
            insCust.prepare(QStringLiteral(R"SQL(
                INSERT INTO customers (name, phone, address, notes, created_at)
                VALUES (:name, :phone, :addr, :notes, :ca)
            )SQL"));
            for (const auto& sc : seedCustomers) {
                insCust.bindValue(QStringLiteral(":name"), sc.name);
                insCust.bindValue(QStringLiteral(":phone"), sc.phone);
                insCust.bindValue(QStringLiteral(":addr"), sc.address);
                insCust.bindValue(QStringLiteral(":notes"), sc.notes);
                insCust.bindValue(QStringLiteral(":ca"), QDateTime::currentDateTime().addDays(-4).toString(Qt::ISODate));
                if (!execPrepared(insCust, outError)) {
                    stepFailed = true;
                    break;
                }
                customerIds.append(insCust.lastInsertId().toInt());
            }
        }

        // Seed 4 real historical sales records across recent days so Dashboard charts & reports reflect real DB rows
        if (!stepFailed) {
            struct SeedSaleItemSpec { int prodIndex; int qty; };
            struct SeedSaleSpec {
                int daysAgo;
                int hour;
                int custIndex; // -1 walk-in
                QString payment;
                double discount;
                QList<SeedSaleItemSpec> items;
            };

            const QList<SeedSaleSpec> seedSales = {
                {3, 13, 0, QStringLiteral("نقدي"), 0.0, {{1, 1}, {6, 3}}},
                {2, 16, 1, QStringLiteral("بطاقة بنكية"), 20.0, {{5, 1}, {7, 1}}},
                {1, 18, 2, QStringLiteral("إنستاباي"), 0.0, {{2, 2}, {9, 1}}},
                {0, 11, -1, QStringLiteral("نقدي"), 0.0, {{0, 2}, {4, 1}, {8, 1}}}
            };

            QSqlQuery insSale(db);
            insSale.prepare(QStringLiteral(R"SQL(
                INSERT INTO sales (receipt_number, customer_id, customer_name, subtotal, discount, total_amount, estimated_profit, has_cost_data, payment_method, notes, created_at)
                VALUES (:rno, :cid, :cname, :sub, :disc, :tot, :prof, 1, :pm, '', :ca)
            )SQL"));

            QSqlQuery insItem(db);
            insItem.prepare(QStringLiteral(R"SQL(
                INSERT INTO sale_items (sale_id, product_id, product_name, quantity, unit_price, unit_cost, total_price)
                VALUES (:sid, :pid, :pname, :qty, :up, :uc, :tp)
            )SQL"));

            int seq = 1;
            for (const auto& ss : seedSales) {
                const QDateTime dt = QDateTime::currentDateTime().addDays(-ss.daysAgo);
                const QDateTime saleDt(dt.date(), QTime(ss.hour, 20));
                const QString receiptNo = QStringLiteral("INV-%1-%2")
                                              .arg(saleDt.date().toString(QStringLiteral("yyyyMMdd")))
                                              .arg(seq++, 4, 10, QLatin1Char('0'));

                double subtotal = 0.0;
                double profit = 0.0;
                for (const auto& it : ss.items) {
                    const auto& sp = seedProducts.at(it.prodIndex);
                    subtotal += sp.price * it.qty;
                    profit += (sp.price - sp.cost) * it.qty;
                }
                const double total = std::max(0.0, subtotal - ss.discount);
                profit -= ss.discount;

                const QVariant custIdVar = (ss.custIndex >= 0) ? QVariant(customerIds.at(ss.custIndex)) : QVariant(QMetaType(QMetaType::Int));
                const QString custName = (ss.custIndex >= 0) ? seedCustomers.at(ss.custIndex).name : QStringLiteral("عميل نقدي");

                insSale.bindValue(QStringLiteral(":rno"), receiptNo);
                insSale.bindValue(QStringLiteral(":cid"), custIdVar);
                insSale.bindValue(QStringLiteral(":cname"), custName);
                insSale.bindValue(QStringLiteral(":sub"), subtotal);
                insSale.bindValue(QStringLiteral(":disc"), ss.discount);
                insSale.bindValue(QStringLiteral(":tot"), total);
                insSale.bindValue(QStringLiteral(":prof"), profit);
                insSale.bindValue(QStringLiteral(":pm"), ss.payment);
                insSale.bindValue(QStringLiteral(":ca"), saleDt.toString(Qt::ISODate));
                if (!execPrepared(insSale, outError)) {
                    stepFailed = true;
                    break;
                }
                const int saleId = insSale.lastInsertId().toInt();

                for (const auto& it : ss.items) {
                    const auto& sp = seedProducts.at(it.prodIndex);
                    const int pid = insertedProductIds.at(it.prodIndex);
                    insItem.bindValue(QStringLiteral(":sid"), saleId);
                    insItem.bindValue(QStringLiteral(":pid"), pid);
                    insItem.bindValue(QStringLiteral(":pname"), sp.name);
                    insItem.bindValue(QStringLiteral(":qty"), it.qty);
                    insItem.bindValue(QStringLiteral(":up"), sp.price);
                    insItem.bindValue(QStringLiteral(":uc"), sp.cost);
                    insItem.bindValue(QStringLiteral(":tp"), sp.price * it.qty);
                    if (!execPrepared(insItem, outError)) {
                        stepFailed = true;
                        break;
                    }
                }
                if (stepFailed) {
                    break;
                }
            }
        }

        // Seed 1 pending order in pending_orders so Queue demonstrably loads on startup
        if (!stepFailed) {
            QJsonArray arr;
            QJsonObject obj;
            obj[QStringLiteral("productId")] = insertedProductIds.at(3);
            obj[QStringLiteral("productName")] = seedProducts.at(3).name;
            obj[QStringLiteral("imagePath")] = seedProducts.at(3).img;
            obj[QStringLiteral("unitPrice")] = seedProducts.at(3).price;
            obj[QStringLiteral("costPrice")] = seedProducts.at(3).cost;
            obj[QStringLiteral("quantity")] = 1;
            obj[QStringLiteral("maxStock")] = seedProducts.at(3).qty;
            arr.append(obj);

            QSqlQuery insPend(db);
            insPend.prepare(QStringLiteral(R"SQL(
                INSERT INTO pending_orders (ticket_id, customer_id, customer_name, discount, payment_method, notes, items_json, created_at)
                VALUES (101, :cid, :cname, 0, 'نقدي', 'إضافة بطاقة تهنئة مع البوكيه', :json, :ca)
            )SQL"));
            insPend.bindValue(QStringLiteral(":cid"), customerIds.at(0));
            insPend.bindValue(QStringLiteral(":cname"), seedCustomers.at(0).name);
            insPend.bindValue(QStringLiteral(":json"), QString::fromUtf8(QJsonDocument(arr).toJson(QJsonDocument::Compact)));
            insPend.bindValue(QStringLiteral(":ca"), nowIso);
            if (!execPrepared(insPend, outError)) {
                stepFailed = true;
            }
        }

        seededOk = !stepFailed;
    } // All QSqlQuery instances destroyed before commit/rollback

    if (!seededOk) {
        db.rollback();
        return false;
    }

    if (!db.commit()) {
        if (outError) {
            *outError = db.lastError().text();
        }
        return false;
    }

    return true;
}

QList<Models::Product> DatabaseManager::loadAllProducts(QString* outError) const {
    QList<Models::Product> list;
    QSqlDatabase db = database();
    QSqlQuery q(db);

    const QString sql = QStringLiteral(R"SQL(
        SELECT p.id, p.name, p.category, p.description, p.price, p.cost_price, p.quantity,
               p.image_path, p.available, p.created_at, p.updated_at,
               COALESCE((SELECT SUM(si.quantity) FROM sale_items si WHERE si.product_id = p.id), 0) AS total_sold
        FROM products p
        ORDER BY p.id ASC
    )SQL");

    if (!execQuery(q, sql, outError)) {
        return list;
    }

    while (q.next()) {
        Models::Product p;
        p.id = q.value(0).toInt();
        p.name = q.value(1).toString();
        p.category = q.value(2).toString();
        p.description = q.value(3).toString();
        p.price = q.value(4).toDouble();
        if (!q.value(5).isNull()) {
            p.costPrice = q.value(5).toDouble();
        }
        p.quantity = q.value(6).toInt();
        p.imagePath = q.value(7).toString();
        p.available = q.value(8).toInt() != 0;
        p.createdAt = q.value(9).toString();
        p.updatedAt = q.value(10).toString();
        p.totalSold = q.value(11).toInt();
        list.append(p);
    }

    return list;
}

std::optional<Models::Product> DatabaseManager::insertProduct(const Models::Product& product, QString* outError) {
    QSqlDatabase db = database();
    const QString now = Utils::ArabicUtils::currentIsoTimestamp();

    QSqlQuery q(db);
    q.prepare(QStringLiteral(R"SQL(
        INSERT INTO products (name, category, description, price, cost_price, quantity, image_path, available, created_at, updated_at)
        VALUES (:name, :cat, :desc, :price, :cost, :qty, :img, :avail, :ca, :ua)
    )SQL"));
    q.bindValue(QStringLiteral(":name"), product.name.trimmed());
    q.bindValue(QStringLiteral(":cat"), product.category.trimmed());
    q.bindValue(QStringLiteral(":desc"), product.description.trimmed());
    q.bindValue(QStringLiteral(":price"), product.price);
    q.bindValue(QStringLiteral(":cost"), product.costPrice.has_value() ? QVariant(*product.costPrice) : QVariant(QMetaType(QMetaType::Double)));
    q.bindValue(QStringLiteral(":qty"), product.quantity);
    q.bindValue(QStringLiteral(":img"), product.imagePath);
    q.bindValue(QStringLiteral(":avail"), product.available ? 1 : 0);
    q.bindValue(QStringLiteral(":ca"), product.createdAt.isEmpty() ? now : product.createdAt);
    q.bindValue(QStringLiteral(":ua"), now);

    if (!execPrepared(q, outError)) {
        return std::nullopt;
    }

    Models::Product inserted = product;
    inserted.id = q.lastInsertId().toInt();
    inserted.createdAt = product.createdAt.isEmpty() ? now : product.createdAt;
    inserted.updatedAt = now;
    return inserted;
}

bool DatabaseManager::insertProductWithExplicitId(const Models::Product& product, QString* outError) {
    QSqlDatabase db = database();
    const QString now = Utils::ArabicUtils::currentIsoTimestamp();

    QSqlQuery q(db);
    q.prepare(QStringLiteral(R"SQL(
        INSERT INTO products (id, name, category, description, price, cost_price, quantity, image_path, available, created_at, updated_at)
        VALUES (:id, :name, :cat, :desc, :price, :cost, :qty, :img, :avail, :ca, :ua)
    )SQL"));
    q.bindValue(QStringLiteral(":id"), product.id);
    q.bindValue(QStringLiteral(":name"), product.name.trimmed());
    q.bindValue(QStringLiteral(":cat"), product.category.trimmed());
    q.bindValue(QStringLiteral(":desc"), product.description.trimmed());
    q.bindValue(QStringLiteral(":price"), product.price);
    q.bindValue(QStringLiteral(":cost"), product.costPrice.has_value() ? QVariant(*product.costPrice) : QVariant(QMetaType(QMetaType::Double)));
    q.bindValue(QStringLiteral(":qty"), product.quantity);
    q.bindValue(QStringLiteral(":img"), product.imagePath);
    q.bindValue(QStringLiteral(":avail"), product.available ? 1 : 0);
    q.bindValue(QStringLiteral(":ca"), product.createdAt.isEmpty() ? now : product.createdAt);
    q.bindValue(QStringLiteral(":ua"), now);

    return execPrepared(q, outError);
}

bool DatabaseManager::updateProduct(const Models::Product& product, QString* outError) {
    QSqlDatabase db = database();
    const QString now = Utils::ArabicUtils::currentIsoTimestamp();

    QSqlQuery q(db);
    q.prepare(QStringLiteral(R"SQL(
        UPDATE products
        SET name = :name, category = :cat, description = :desc, price = :price,
            cost_price = :cost, quantity = :qty, image_path = :img, available = :avail,
            updated_at = :ua
        WHERE id = :id
    )SQL"));
    q.bindValue(QStringLiteral(":name"), product.name.trimmed());
    q.bindValue(QStringLiteral(":cat"), product.category.trimmed());
    q.bindValue(QStringLiteral(":desc"), product.description.trimmed());
    q.bindValue(QStringLiteral(":price"), product.price);
    q.bindValue(QStringLiteral(":cost"), product.costPrice.has_value() ? QVariant(*product.costPrice) : QVariant(QMetaType(QMetaType::Double)));
    q.bindValue(QStringLiteral(":qty"), product.quantity);
    q.bindValue(QStringLiteral(":img"), product.imagePath);
    q.bindValue(QStringLiteral(":avail"), product.available ? 1 : 0);
    q.bindValue(QStringLiteral(":ua"), now);
    q.bindValue(QStringLiteral(":id"), product.id);

    return execPrepared(q, outError);
}

bool DatabaseManager::deleteProduct(int productId, QString* outError) {
    QSqlDatabase db = database();
    QSqlQuery q(db);
    q.prepare(QStringLiteral("DELETE FROM products WHERE id = :id"));
    q.bindValue(QStringLiteral(":id"), productId);
    return execPrepared(q, outError);
}

bool DatabaseManager::updateProductStock(int productId, int newQuantity, QString* outError) {
    if (newQuantity < 0) {
        if (outError) {
            *outError = QStringLiteral("لا يمكن أن تكون كمية المخزون سالبة.");
        }
        return false;
    }
    QSqlDatabase db = database();
    QSqlQuery q(db);
    q.prepare(QStringLiteral("UPDATE products SET quantity = :qty, updated_at = :ua WHERE id = :id"));
    q.bindValue(QStringLiteral(":qty"), newQuantity);
    q.bindValue(QStringLiteral(":ua"), Utils::ArabicUtils::currentIsoTimestamp());
    q.bindValue(QStringLiteral(":id"), productId);
    return execPrepared(q, outError);
}

QList<Models::Customer> DatabaseManager::loadAllCustomers(QString* outError) const {
    QList<Models::Customer> list;
    QSqlDatabase db = database();
    QSqlQuery q(db);

    const QString sql = QStringLiteral(R"SQL(
        SELECT c.id, c.name, c.phone, c.address, c.notes, c.created_at,
               COALESCE(COUNT(s.id), 0) AS orders_count,
               COALESCE(SUM(s.total_amount), 0.0) AS total_spent
        FROM customers c
        LEFT JOIN sales s ON s.customer_id = c.id
        GROUP BY c.id
        ORDER BY c.id DESC
    )SQL");

    if (!execQuery(q, sql, outError)) {
        return list;
    }

    while (q.next()) {
        Models::Customer c;
        c.id = q.value(0).toInt();
        c.name = q.value(1).toString();
        c.phone = q.value(2).toString();
        c.address = q.value(3).toString();
        c.notes = q.value(4).toString();
        c.createdAt = q.value(5).toString();
        c.totalOrders = q.value(6).toInt();
        c.totalSpent = q.value(7).toDouble();
        list.append(c);
    }
    return list;
}

std::optional<Models::Customer> DatabaseManager::insertCustomer(const Models::Customer& customer, QString* outError) {
    QSqlDatabase db = database();
    const QString now = Utils::ArabicUtils::currentIsoTimestamp();
    QSqlQuery q(db);
    q.prepare(QStringLiteral(R"SQL(
        INSERT INTO customers (name, phone, address, notes, created_at)
        VALUES (:name, :phone, :addr, :notes, :ca)
    )SQL"));
    q.bindValue(QStringLiteral(":name"), customer.name.trimmed());
    q.bindValue(QStringLiteral(":phone"), customer.phone.trimmed());
    q.bindValue(QStringLiteral(":addr"), customer.address.trimmed());
    q.bindValue(QStringLiteral(":notes"), customer.notes.trimmed());
    q.bindValue(QStringLiteral(":ca"), now);

    if (!execPrepared(q, outError)) {
        return std::nullopt;
    }

    Models::Customer saved = customer;
    saved.id = q.lastInsertId().toInt();
    saved.createdAt = now;
    return saved;
}

bool DatabaseManager::updateCustomer(const Models::Customer& customer, QString* outError) {
    QSqlDatabase db = database();
    QSqlQuery q(db);
    q.prepare(QStringLiteral(R"SQL(
        UPDATE customers
        SET name = :name, phone = :phone, address = :addr, notes = :notes
        WHERE id = :id
    )SQL"));
    q.bindValue(QStringLiteral(":name"), customer.name.trimmed());
    q.bindValue(QStringLiteral(":phone"), customer.phone.trimmed());
    q.bindValue(QStringLiteral(":addr"), customer.address.trimmed());
    q.bindValue(QStringLiteral(":notes"), customer.notes.trimmed());
    q.bindValue(QStringLiteral(":id"), customer.id);
    return execPrepared(q, outError);
}

bool DatabaseManager::deleteCustomer(int customerId, QString* outError) {
    QSqlDatabase db = database();
    QSqlQuery q(db);
    q.prepare(QStringLiteral("DELETE FROM customers WHERE id = :id"));
    q.bindValue(QStringLiteral(":id"), customerId);
    return execPrepared(q, outError);
}

QString DatabaseManager::generateNextReceiptNumber() const {
    QSqlDatabase db = database();
    const QString todayPrefix = QStringLiteral("INV-%1-")
                                    .arg(QDate::currentDate().toString(QStringLiteral("yyyyMMdd")));
    QSqlQuery q(db);
    q.prepare(QStringLiteral("SELECT receipt_number FROM sales WHERE receipt_number LIKE :prefix ORDER BY id DESC LIMIT 1"));
    q.bindValue(QStringLiteral(":prefix"), todayPrefix + QLatin1Char('%'));
    int nextSeq = 1;
    if (q.exec() && q.next()) {
        const QString last = q.value(0).toString();
        const QString tail = last.mid(todayPrefix.size());
        bool ok = false;
        const int val = tail.toInt(&ok);
        if (ok) {
            nextSeq = val + 1;
        }
    }
    return todayPrefix + QStringLiteral("%1").arg(nextSeq, 4, 10, QLatin1Char('0'));
}

std::optional<Models::Sale> DatabaseManager::recordSaleTransaction(const Models::Sale& saleDraft, QString* outError) {
    if (saleDraft.items.isEmpty()) {
        if (outError) {
            *outError = QStringLiteral("سلة المبيعات فارغة.");
        }
        return std::nullopt;
    }

    QSqlDatabase db = database();
    if (!db.transaction()) {
        if (outError) {
            *outError = QStringLiteral("تعذر بدء معاملة قاعدة البيانات: ") + db.lastError().text();
        }
        return std::nullopt;
    }

    const QString now = Utils::ArabicUtils::currentIsoTimestamp();
    const QString receiptNo = saleDraft.receiptNumber.isEmpty() ? generateNextReceiptNumber() : saleDraft.receiptNumber;

    double subtotal = 0.0;
    double profit = 0.0;
    bool hasAnyCost = false;

    QList<Models::SaleItem> verifiedItems;
    verifiedItems.reserve(saleDraft.items.size());

    bool txOk = true;
    Models::Sale saved = saleDraft;
    {
        QSqlQuery checkProd(db);
        checkProd.prepare(QStringLiteral("SELECT name, price, cost_price, quantity, available FROM products WHERE id = :id"));

        QSqlQuery updStock(db);
        updStock.prepare(QStringLiteral("UPDATE products SET quantity = :qty, updated_at = :ua WHERE id = :id"));

        QSqlQuery insInv(db);
        insInv.prepare(QStringLiteral(R"SQL(
            INSERT INTO inventory_movements (product_id, product_name, movement_type, quantity_change, previous_quantity, new_quantity, note, created_at)
            VALUES (:pid, :pname, 'بيع', :qchg, :prevq, :newq, :note, :ca)
        )SQL"));

        struct StockDeltaRecord {
            int productId;
            QString productName;
            int prevQty;
            int newQty;
            int soldQty;
        };
        QList<StockDeltaRecord> stockUpdates;

        for (const auto& item : saleDraft.items) {
            if (item.quantity <= 0) {
                if (outError) {
                    *outError = QStringLiteral("كمية غير صالحة للمنتج: ") + item.productName;
                }
                txOk = false;
                break;
            }

            checkProd.bindValue(QStringLiteral(":id"), item.productId);
            if (!execPrepared(checkProd, outError) || !checkProd.next()) {
                if (outError && outError->isEmpty()) {
                    *outError = QStringLiteral("المنتج غير موجود في قاعدة البيانات: ") + item.productName;
                }
                txOk = false;
                break;
            }

            const QString dbName = checkProd.value(0).toString();
            const double dbPrice = checkProd.value(1).toDouble();
            const QVariant dbCostVar = checkProd.value(2);
            const int dbQty = checkProd.value(3).toInt();
            const bool dbAvail = checkProd.value(4).toInt() != 0;
            checkProd.finish();

            if (!dbAvail) {
                if (outError) {
                    *outError = QStringLiteral("المنتج متوقف عن البيع حالياً: ") + dbName;
                }
                txOk = false;
                break;
            }
            if (dbQty < item.quantity) {
                if (outError) {
                    *outError = QStringLiteral("الكمية المتاحة في المخزون غير كافية للمنتج: %1 (المتاح: %2)")
                                    .arg(dbName)
                                    .arg(dbQty);
                }
                txOk = false;
                break;
            }

            const double effectivePrice = (item.unitPrice > 0.0) ? item.unitPrice : dbPrice;
            Models::SaleItem vi;
            vi.productId = item.productId;
            vi.productName = dbName;
            vi.quantity = item.quantity;
            vi.unitPrice = effectivePrice;
            if (!dbCostVar.isNull()) {
                vi.unitCost = dbCostVar.toDouble();
                hasAnyCost = true;
                profit += (effectivePrice - *vi.unitCost) * item.quantity;
            }
            vi.totalPrice = effectivePrice * item.quantity;
            subtotal += vi.totalPrice;
            verifiedItems.append(vi);

            const int newQty = dbQty - item.quantity;
            updStock.bindValue(QStringLiteral(":qty"), newQty);
            updStock.bindValue(QStringLiteral(":ua"), now);
            updStock.bindValue(QStringLiteral(":id"), item.productId);
            if (!execPrepared(updStock, outError)) {
                txOk = false;
                break;
            }

            stockUpdates.append({item.productId, dbName, dbQty, newQty, item.quantity});
        }

        const double discount = std::max(0.0, std::min(saleDraft.discount, subtotal));
        const double finalTotal = std::max(0.0, subtotal - discount);
        if (hasAnyCost) {
            profit -= discount;
        }

        int saleId = 0;
        if (txOk) {
            QSqlQuery insSale(db);
            insSale.prepare(QStringLiteral(R"SQL(
                INSERT INTO sales (receipt_number, customer_id, customer_name, subtotal, discount, total_amount, estimated_profit, has_cost_data, payment_method, notes, created_at)
                VALUES (:rno, :cid, :cname, :sub, :disc, :tot, :prof, :hcd, :pm, :notes, :ca)
            )SQL"));
            insSale.bindValue(QStringLiteral(":rno"), receiptNo);
            insSale.bindValue(QStringLiteral(":cid"), saleDraft.customerId > 0 ? QVariant(saleDraft.customerId) : QVariant(QMetaType(QMetaType::Int)));
            insSale.bindValue(QStringLiteral(":cname"), saleDraft.customerName.trimmed().isEmpty() ? QStringLiteral("عميل نقدي") : saleDraft.customerName.trimmed());
            insSale.bindValue(QStringLiteral(":sub"), subtotal);
            insSale.bindValue(QStringLiteral(":disc"), discount);
            insSale.bindValue(QStringLiteral(":tot"), finalTotal);
            insSale.bindValue(QStringLiteral(":prof"), profit);
            insSale.bindValue(QStringLiteral(":hcd"), hasAnyCost ? 1 : 0);
            insSale.bindValue(QStringLiteral(":pm"), saleDraft.paymentMethod.trimmed().isEmpty() ? QStringLiteral("نقدي") : saleDraft.paymentMethod.trimmed());
            insSale.bindValue(QStringLiteral(":notes"), saleDraft.notes.isNull() ? QStringLiteral("") : saleDraft.notes);
            insSale.bindValue(QStringLiteral(":ca"), now);

            if (!execPrepared(insSale, outError)) {
                txOk = false;
            } else {
                saleId = insSale.lastInsertId().toInt();
            }
        }

        if (txOk) {
            QSqlQuery insItem(db);
            insItem.prepare(QStringLiteral(R"SQL(
                INSERT INTO sale_items (sale_id, product_id, product_name, quantity, unit_price, unit_cost, total_price)
                VALUES (:sid, :pid, :pname, :qty, :up, :uc, :tp)
            )SQL"));

            for (auto& vi : verifiedItems) {
                vi.saleId = saleId;
                insItem.bindValue(QStringLiteral(":sid"), saleId);
                insItem.bindValue(QStringLiteral(":pid"), vi.productId);
                insItem.bindValue(QStringLiteral(":pname"), vi.productName);
                insItem.bindValue(QStringLiteral(":qty"), vi.quantity);
                insItem.bindValue(QStringLiteral(":up"), vi.unitPrice);
                insItem.bindValue(QStringLiteral(":uc"), vi.unitCost.has_value() ? QVariant(*vi.unitCost) : QVariant(QMetaType(QMetaType::Double)));
                insItem.bindValue(QStringLiteral(":tp"), vi.totalPrice);
                if (!execPrepared(insItem, outError)) {
                    txOk = false;
                    break;
                }
                vi.id = insItem.lastInsertId().toInt();
            }
        }

        if (txOk) {
            for (const auto& su : stockUpdates) {
                insInv.bindValue(QStringLiteral(":pid"), su.productId);
                insInv.bindValue(QStringLiteral(":pname"), su.productName);
                insInv.bindValue(QStringLiteral(":qchg"), -su.soldQty);
                insInv.bindValue(QStringLiteral(":prevq"), su.prevQty);
                insInv.bindValue(QStringLiteral(":newq"), su.newQty);
                insInv.bindValue(QStringLiteral(":note"), QStringLiteral("فاتورة رقم ") + receiptNo);
                insInv.bindValue(QStringLiteral(":ca"), now);
                if (!execPrepared(insInv, outError)) {
                    txOk = false;
                    break;
                }
            }
        }

        if (txOk) {
            saved.id = saleId;
            saved.receiptNumber = receiptNo;
            saved.customerName = saleDraft.customerName.trimmed().isEmpty() ? QStringLiteral("عميل نقدي") : saleDraft.customerName.trimmed();
            saved.paymentMethod = saleDraft.paymentMethod.trimmed().isEmpty() ? QStringLiteral("نقدي") : saleDraft.paymentMethod.trimmed();
            saved.subtotal = subtotal;
            saved.discount = discount;
            saved.totalAmount = finalTotal;
            saved.estimatedProfit = profit;
            saved.hasCostData = hasAnyCost;
            saved.createdAt = now;
            saved.items = verifiedItems;
        }
    } // All QSqlQuery instances destroyed before commit/rollback

    if (!txOk) {
        db.rollback();
        return std::nullopt;
    }

    if (!db.commit()) {
        if (outError) {
            *outError = db.lastError().text();
        }
        return std::nullopt;
    }
    return saved;
}

QList<Models::Sale> DatabaseManager::loadSales(const QString& fromIsoDate,
                                               const QString& toIsoDate,
                                               const QString& receiptSearch,
                                               int customerIdFilter,
                                               QString* outError) const {
    QList<Models::Sale> results;
    QSqlDatabase db = database();

    QString sql = QStringLiteral(R"SQL(
        SELECT id, receipt_number, COALESCE(customer_id, 0), customer_name, subtotal, discount,
               total_amount, estimated_profit, has_cost_data, payment_method, notes, created_at
        FROM sales
        WHERE 1=1
    )SQL");

    if (!fromIsoDate.isEmpty()) {
        sql += QStringLiteral(" AND substr(created_at, 1, 10) >= :fromDate");
    }
    if (!toIsoDate.isEmpty()) {
        sql += QStringLiteral(" AND substr(created_at, 1, 10) <= :toDate");
    }
    if (!receiptSearch.trimmed().isEmpty()) {
        sql += QStringLiteral(" AND (receipt_number LIKE :search OR customer_name LIKE :search)");
    }
    if (customerIdFilter > 0) {
        sql += QStringLiteral(" AND customer_id = :custId");
    }
    sql += QStringLiteral(" ORDER BY created_at DESC, id DESC");

    QSqlQuery q(db);
    q.prepare(sql);
    if (!fromIsoDate.isEmpty()) {
        q.bindValue(QStringLiteral(":fromDate"), fromIsoDate);
    }
    if (!toIsoDate.isEmpty()) {
        q.bindValue(QStringLiteral(":toDate"), toIsoDate);
    }
    if (!receiptSearch.trimmed().isEmpty()) {
        q.bindValue(QStringLiteral(":search"), QLatin1Char('%') + receiptSearch.trimmed() + QLatin1Char('%'));
    }
    if (customerIdFilter > 0) {
        q.bindValue(QStringLiteral(":custId"), customerIdFilter);
    }

    if (!execPrepared(q, outError)) {
        return results;
    }

    QSqlQuery iq(db);
    iq.prepare(QStringLiteral(R"SQL(
        SELECT id, sale_id, COALESCE(product_id, 0), product_name, quantity, unit_price, unit_cost, total_price
        FROM sale_items
        WHERE sale_id = :sid
        ORDER BY id ASC
    )SQL"));

    while (q.next()) {
        Models::Sale s;
        s.id = q.value(0).toInt();
        s.receiptNumber = q.value(1).toString();
        s.customerId = q.value(2).toInt();
        s.customerName = q.value(3).toString();
        s.subtotal = q.value(4).toDouble();
        s.discount = q.value(5).toDouble();
        s.totalAmount = q.value(6).toDouble();
        s.estimatedProfit = q.value(7).toDouble();
        s.hasCostData = q.value(8).toInt() != 0;
        s.paymentMethod = q.value(9).toString();
        s.notes = q.value(10).toString();
        s.createdAt = q.value(11).toString();

        iq.bindValue(QStringLiteral(":sid"), s.id);
        if (iq.exec()) {
            while (iq.next()) {
                Models::SaleItem si;
                si.id = iq.value(0).toInt();
                si.saleId = iq.value(1).toInt();
                si.productId = iq.value(2).toInt();
                si.productName = iq.value(3).toString();
                si.quantity = iq.value(4).toInt();
                si.unitPrice = iq.value(5).toDouble();
                if (!iq.value(6).isNull()) {
                    si.unitCost = iq.value(6).toDouble();
                }
                si.totalPrice = iq.value(7).toDouble();
                s.items.append(si);
            }
        }
        results.append(s);
    }

    return results;
}

std::optional<Models::Sale> DatabaseManager::loadSaleById(int saleId, QString* outError) const {
    QSqlDatabase db = database();
    QSqlQuery q(db);
    q.prepare(QStringLiteral(R"SQL(
        SELECT id, receipt_number, COALESCE(customer_id, 0), customer_name, subtotal, discount,
               total_amount, estimated_profit, has_cost_data, payment_method, notes, created_at
        FROM sales WHERE id = :id
    )SQL"));
    q.bindValue(QStringLiteral(":id"), saleId);
    if (!execPrepared(q, outError) || !q.next()) {
        return std::nullopt;
    }

    Models::Sale s;
    s.id = q.value(0).toInt();
    s.receiptNumber = q.value(1).toString();
    s.customerId = q.value(2).toInt();
    s.customerName = q.value(3).toString();
    s.subtotal = q.value(4).toDouble();
    s.discount = q.value(5).toDouble();
    s.totalAmount = q.value(6).toDouble();
    s.estimatedProfit = q.value(7).toDouble();
    s.hasCostData = q.value(8).toInt() != 0;
    s.paymentMethod = q.value(9).toString();
    s.notes = q.value(10).toString();
    s.createdAt = q.value(11).toString();

    QSqlQuery iq(db);
    iq.prepare(QStringLiteral(R"SQL(
        SELECT id, sale_id, COALESCE(product_id, 0), product_name, quantity, unit_price, unit_cost, total_price
        FROM sale_items WHERE sale_id = :sid ORDER BY id ASC
    )SQL"));
    iq.bindValue(QStringLiteral(":sid"), s.id);
    if (execPrepared(iq, outError)) {
        while (iq.next()) {
            Models::SaleItem si;
            si.id = iq.value(0).toInt();
            si.saleId = iq.value(1).toInt();
            si.productId = iq.value(2).toInt();
            si.productName = iq.value(3).toString();
            si.quantity = iq.value(4).toInt();
            si.unitPrice = iq.value(5).toDouble();
            if (!iq.value(6).isNull()) {
                si.unitCost = iq.value(6).toDouble();
            }
            si.totalPrice = iq.value(7).toDouble();
            s.items.append(si);
        }
    }
    return s;
}

bool DatabaseManager::insertInventoryMovement(const Models::InventoryMovement& movement, QString* outError) {
    QSqlDatabase db = database();
    QSqlQuery q(db);
    q.prepare(QStringLiteral(R"SQL(
        INSERT INTO inventory_movements (product_id, product_name, movement_type, quantity_change, previous_quantity, new_quantity, note, created_at)
        VALUES (:pid, :pname, :mtype, :qchg, :prevq, :newq, :note, :ca)
    )SQL"));
    q.bindValue(QStringLiteral(":pid"), movement.productId > 0 ? QVariant(movement.productId) : QVariant(QMetaType(QMetaType::Int)));
    q.bindValue(QStringLiteral(":pname"), movement.productName);
    q.bindValue(QStringLiteral(":mtype"), movement.movementType);
    q.bindValue(QStringLiteral(":qchg"), movement.quantityChange);
    q.bindValue(QStringLiteral(":prevq"), movement.previousQuantity);
    q.bindValue(QStringLiteral(":newq"), movement.newQuantity);
    q.bindValue(QStringLiteral(":note"), movement.note);
    q.bindValue(QStringLiteral(":ca"), movement.createdAt.isEmpty() ? Utils::ArabicUtils::currentIsoTimestamp() : movement.createdAt);
    return execPrepared(q, outError);
}

QList<Models::InventoryMovement> DatabaseManager::loadInventoryMovements(int limit, QString* outError) const {
    QList<Models::InventoryMovement> list;
    QSqlDatabase db = database();
    QSqlQuery q(db);
    q.prepare(QStringLiteral(R"SQL(
        SELECT id, COALESCE(product_id, 0), product_name, movement_type, quantity_change,
               previous_quantity, new_quantity, note, created_at
        FROM inventory_movements
        ORDER BY created_at DESC, id DESC
        LIMIT :lim
    )SQL"));
    q.bindValue(QStringLiteral(":lim"), limit);

    if (!execPrepared(q, outError)) {
        return list;
    }

    while (q.next()) {
        Models::InventoryMovement m;
        m.id = q.value(0).toInt();
        m.productId = q.value(1).toInt();
        m.productName = q.value(2).toString();
        m.movementType = q.value(3).toString();
        m.quantityChange = q.value(4).toInt();
        m.previousQuantity = q.value(5).toInt();
        m.newQuantity = q.value(6).toInt();
        m.note = q.value(7).toString();
        m.createdAt = q.value(8).toString();
        list.append(m);
    }
    return list;
}

bool DatabaseManager::savePendingOrdersQueue(const DS::Queue<Models::PendingOrder>& queue, QString* outError) {
    QSqlDatabase db = database();
    if (!db.transaction()) {
        if (outError) {
            *outError = db.lastError().text();
        }
        return false;
    }

    bool ok = true;
    {
        QSqlQuery del(db);
        if (!execQuery(del, QStringLiteral("DELETE FROM pending_orders"), outError)) {
            ok = false;
        }
        del.clear();

        if (ok && !queue.isEmpty()) {
            QSqlQuery ins(db);
            ins.prepare(QStringLiteral(R"SQL(
                INSERT INTO pending_orders (ticket_id, customer_id, customer_name, discount, payment_method, notes, items_json, created_at)
                VALUES (:tid, :cid, :cname, :disc, :pm, :notes, :json, :ca)
            )SQL"));

            const QString fallbackNow = Utils::ArabicUtils::currentIsoTimestamp();
            queue.forEach([&](const Models::PendingOrder& po) {
                if (!ok) {
                    return;
                }
                QJsonArray arr;
                for (std::size_t i = 0; i < po.items.size(); ++i) {
                    const auto& ci = po.items[i];
                    QJsonObject obj;
                    obj[QStringLiteral("productId")] = ci.productId;
                    obj[QStringLiteral("productName")] = ci.productName;
                    obj[QStringLiteral("imagePath")] = ci.imagePath;
                    obj[QStringLiteral("unitPrice")] = ci.unitPrice;
                    if (ci.costPrice.has_value()) {
                        obj[QStringLiteral("costPrice")] = *ci.costPrice;
                    }
                    obj[QStringLiteral("quantity")] = ci.quantity;
                    obj[QStringLiteral("maxStock")] = ci.maxStock;
                    arr.append(obj);
                }

                ins.bindValue(QStringLiteral(":tid"), po.ticketId);
                ins.bindValue(QStringLiteral(":cid"), po.customerId);
                ins.bindValue(QStringLiteral(":cname"), po.customerName.trimmed().isEmpty() ? QStringLiteral("عميل نقدي") : po.customerName.trimmed());
                ins.bindValue(QStringLiteral(":disc"), po.discount);
                ins.bindValue(QStringLiteral(":pm"), po.paymentMethod.trimmed().isEmpty() ? QStringLiteral("نقدي") : po.paymentMethod.trimmed());
                ins.bindValue(QStringLiteral(":notes"), po.notes.isNull() ? QStringLiteral("") : po.notes);
                ins.bindValue(QStringLiteral(":json"), QString::fromUtf8(QJsonDocument(arr).toJson(QJsonDocument::Compact)));
                ins.bindValue(QStringLiteral(":ca"), po.createdAt.isEmpty() ? fallbackNow : po.createdAt);
                if (!execPrepared(ins, outError)) {
                    ok = false;
                }
            });
        }
    }

    if (!ok) {
        db.rollback();
        return false;
    }
    if (!db.commit()) {
        if (outError) {
            *outError = db.lastError().text();
        }
        return false;
    }
    return true;
}

QList<Models::PendingOrder> DatabaseManager::loadPendingOrders(QString* outError) const {
    QList<Models::PendingOrder> list;
    QSqlDatabase db = database();
    QSqlQuery q(db);
    if (!execQuery(q, QStringLiteral(R"SQL(
            SELECT ticket_id, customer_id, customer_name, discount, payment_method, notes, items_json, created_at
            FROM pending_orders ORDER BY id ASC
        )SQL"), outError)) {
        return list;
    }

    while (q.next()) {
        Models::PendingOrder po;
        po.ticketId = q.value(0).toInt();
        po.customerId = q.value(1).toInt();
        po.customerName = q.value(2).toString();
        po.discount = q.value(3).toDouble();
        po.paymentMethod = q.value(4).toString();
        po.notes = q.value(5).toString();
        po.createdAt = q.value(7).toString();

        const QJsonDocument doc = QJsonDocument::fromJson(q.value(6).toString().toUtf8());
        if (doc.isArray()) {
            for (const QJsonValue& val : doc.array()) {
                const QJsonObject obj = val.toObject();
                Models::CartItem ci;
                ci.productId = obj[QStringLiteral("productId")].toInt();
                ci.productName = obj[QStringLiteral("productName")].toString();
                ci.imagePath = obj[QStringLiteral("imagePath")].toString();
                ci.unitPrice = obj[QStringLiteral("unitPrice")].toDouble();
                if (obj.contains(QStringLiteral("costPrice"))) {
                    ci.costPrice = obj[QStringLiteral("costPrice")].toDouble();
                }
                ci.quantity = obj[QStringLiteral("quantity")].toInt();
                ci.maxStock = obj[QStringLiteral("maxStock")].toInt();
                po.items.pushBack(ci);
            }
        }
        list.append(po);
    }
    return list;
}

Models::ShopSettings DatabaseManager::loadSettings(QString* outError) const {
    Models::ShopSettings s;
    QSqlDatabase db = database();
    QSqlQuery q(db);
    if (execQuery(q, QStringLiteral(
            "SELECT shop_name, shop_phone, shop_address, shop_email, shop_logo_path, currency, low_stock_threshold, "
            "language, invoice_format, receipt_format, footer_message, theme_color, tax_enabled, tax_rate "
            "FROM shop_settings WHERE id = 1"), outError)) {
        if (q.next()) {
            s.shopName = q.value(0).toString();
            s.shopPhone = q.value(1).toString();
            s.shopAddress = q.value(2).toString();
            s.shopEmail = q.value(3).toString();
            s.shopLogoPath = q.value(4).toString();
            s.currency = q.value(5).toString();
            s.lowStockThreshold = q.value(6).toInt();
            s.language = q.value(7).toString();
            s.invoiceFormat = q.value(8).toString();
            s.receiptFormat = q.value(9).toString();
            s.footerMessage = q.value(10).toString();
            s.themeColor = q.value(11).toString();
            s.taxEnabled = q.value(12).toInt() != 0;
            s.taxRate = q.value(13).toDouble();
        }
    }
    return s;
}

bool DatabaseManager::saveSettings(const Models::ShopSettings& settings, QString* outError) {
    QSqlDatabase db = database();

    struct SettingColumnMigration {
        QString name;
        QString definition;
    };
    const QList<SettingColumnMigration> settingColumns = {
        {QStringLiteral("shop_email"), QStringLiteral("TEXT NOT NULL DEFAULT ''")},
        {QStringLiteral("language"), QStringLiteral("TEXT NOT NULL DEFAULT 'ar'")},
        {QStringLiteral("invoice_format"), QStringLiteral("TEXT NOT NULL DEFAULT 'A4'")},
        {QStringLiteral("receipt_format"), QStringLiteral("TEXT NOT NULL DEFAULT 'A4'")},
        {QStringLiteral("footer_message"), QStringLiteral("TEXT NOT NULL DEFAULT 'شكراً لتعاملكم معنا • زهورنا تُسعد يومكم'")},
        {QStringLiteral("theme_color"), QStringLiteral("TEXT NOT NULL DEFAULT '#657A62'")},
        {QStringLiteral("tax_enabled"), QStringLiteral("INTEGER NOT NULL DEFAULT 0")},
        {QStringLiteral("tax_rate"), QStringLiteral("REAL NOT NULL DEFAULT 0")}
    };
    QSqlQuery pragma(db);
    if (!execQuery(pragma, QStringLiteral("PRAGMA table_info(shop_settings)"), outError)) {
        return false;
    }
    QSet<QString> existingColumns;
    while (pragma.next()) {
        existingColumns.insert(pragma.value(1).toString());
    }
    for (const auto& migration : settingColumns) {
        if (existingColumns.contains(migration.name)) {
            continue;
        }
        QSqlQuery alter(db);
        const QString statement = QStringLiteral("ALTER TABLE shop_settings ADD COLUMN %1 %2")
                                      .arg(migration.name, migration.definition);
        if (!execQuery(alter, statement, outError)) {
            return false;
        }
    }

    QSqlQuery q(db);
    q.prepare(QStringLiteral(R"SQL(
        INSERT INTO shop_settings (
            id, shop_name, shop_phone, shop_address, shop_email, shop_logo_path, currency, low_stock_threshold,
            language, invoice_format, receipt_format, footer_message, theme_color, tax_enabled, tax_rate
        )
        VALUES (
            1, :name, :phone, :addr, :email, :logo, :curr, :thresh,
            :language, :invoiceFormat, :receiptFormat, :footer, :themeColor, :taxEnabled, :taxRate
        )
        ON CONFLICT(id) DO UPDATE SET
            shop_name = excluded.shop_name,
            shop_phone = excluded.shop_phone,
            shop_address = excluded.shop_address,
            shop_email = excluded.shop_email,
            shop_logo_path = excluded.shop_logo_path,
            currency = excluded.currency,
            low_stock_threshold = excluded.low_stock_threshold,
            language = excluded.language,
            invoice_format = excluded.invoice_format,
            receipt_format = excluded.receipt_format,
            footer_message = excluded.footer_message,
            theme_color = excluded.theme_color,
            tax_enabled = excluded.tax_enabled,
            tax_rate = excluded.tax_rate
    )SQL"));
    q.bindValue(QStringLiteral(":name"), settings.shopName.trimmed());
    q.bindValue(QStringLiteral(":phone"), settings.shopPhone.trimmed());
    q.bindValue(QStringLiteral(":addr"), settings.shopAddress.trimmed());
    q.bindValue(QStringLiteral(":email"), settings.shopEmail.trimmed().isEmpty() ? QStringLiteral("") : settings.shopEmail.trimmed());
    q.bindValue(QStringLiteral(":logo"), settings.shopLogoPath);
    q.bindValue(QStringLiteral(":curr"), settings.currency.trimmed().isEmpty() ? QStringLiteral("ج.م") : settings.currency.trimmed());
    q.bindValue(QStringLiteral(":thresh"), std::max(1, settings.lowStockThreshold));
    q.bindValue(QStringLiteral(":language"), settings.language.trimmed().isEmpty() ? QStringLiteral("ar") : settings.language.trimmed());
    q.bindValue(QStringLiteral(":invoiceFormat"), settings.invoiceFormat.trimmed().isEmpty() ? QStringLiteral("A4") : settings.invoiceFormat.trimmed());
    q.bindValue(QStringLiteral(":receiptFormat"), settings.receiptFormat.trimmed().isEmpty() ? QStringLiteral("A4") : settings.receiptFormat.trimmed());
    q.bindValue(QStringLiteral(":footer"), settings.footerMessage.trimmed().isEmpty() ? QStringLiteral("شكراً لتعاملكم معنا • زهورنا تُسعد يومكم") : settings.footerMessage.trimmed());
    q.bindValue(QStringLiteral(":themeColor"), settings.themeColor.trimmed().isEmpty() ? QStringLiteral("#657A62") : settings.themeColor.trimmed());
    q.bindValue(QStringLiteral(":taxEnabled"), settings.taxEnabled ? 1 : 0);
    q.bindValue(QStringLiteral(":taxRate"), std::clamp(settings.taxRate, 0.0, 100.0));
    return execPrepared(q, outError);
}

Models::DashboardStats DatabaseManager::computeDashboardStats(int lowStockThreshold, int pendingQueueCount, QString* outError) const {
    Models::DashboardStats stats;
    stats.pendingOrdersCount = pendingQueueCount;
    QSqlDatabase db = database();

    QSqlQuery pq(db);
    pq.prepare(QStringLiteral(R"SQL(
        SELECT
            COUNT(*) AS total_prods,
            COALESCE(SUM(CASE WHEN available = 1 AND quantity > 0 THEN 1 ELSE 0 END), 0) AS avail_prods,
            COALESCE(SUM(CASE WHEN quantity > 0 AND quantity <= :thresh THEN 1 ELSE 0 END), 0) AS low_prods,
            COALESCE(SUM(CASE WHEN quantity <= 0 THEN 1 ELSE 0 END), 0) AS out_prods,
            COALESCE(SUM(quantity), 0) AS total_units,
            COALESCE(SUM(quantity * price), 0.0) AS inv_value
        FROM products
    )SQL"));
    pq.bindValue(QStringLiteral(":thresh"), lowStockThreshold);
    if (execPrepared(pq, outError) && pq.next()) {
        stats.totalProducts = pq.value(0).toInt();
        stats.availableProducts = pq.value(1).toInt();
        stats.lowStockProducts = pq.value(2).toInt();
        stats.outOfStockProducts = pq.value(3).toInt();
        stats.totalInventoryUnits = pq.value(4).toInt();
        stats.totalInventoryValue = pq.value(5).toDouble();
    }

    QSqlQuery sq(db);
    if (execQuery(sq, QStringLiteral(R"SQL(
            SELECT
                COUNT(*),
                COALESCE(SUM(total_amount), 0.0),
                COALESCE(SUM(CASE WHEN has_cost_data = 1 THEN estimated_profit ELSE 0.0 END), 0.0),
                COALESCE(MAX(has_cost_data), 0)
            FROM sales
        )SQL"), outError) && sq.next()) {
        stats.totalOrdersCount = sq.value(0).toInt();
        stats.totalSalesRevenue = sq.value(1).toDouble();
        stats.totalProfit = sq.value(2).toDouble();
        stats.hasCostData = sq.value(3).toInt() != 0;
    }

    // Last 7 days daily sales chart data (always populate all 7 days cleanly)
    const QDate today = QDate::currentDate();
    const QDate weekAgo = today.addDays(-6);
    const QList<Models::DailyMetric> rawDaily = computeDailyReport(
        weekAgo.toString(Qt::ISODate), today.toString(Qt::ISODate), outError);

    for (int offset = 6; offset >= 0; --offset) {
        const QDate d = today.addDays(-offset);
        const QString iso = d.toString(Qt::ISODate);
        Models::DailyMetric dm;
        dm.isoDate = iso;
        dm.label = d.toString(QStringLiteral("MM/dd"));
        for (const auto& existing : rawDaily) {
            if (existing.isoDate == iso) {
                dm.revenue = existing.revenue;
                dm.ordersCount = existing.ordersCount;
                dm.profit = existing.profit;
                break;
            }
        }
        stats.dailySales.append(dm);
    }

    stats.topProducts = computeTopProductsReport(QString(), QString(), 6, outError);
    return stats;
}

QList<Models::DailyMetric> DatabaseManager::computeDailyReport(const QString& fromIsoDate, const QString& toIsoDate, QString* outError) const {
    QList<Models::DailyMetric> list;
    QSqlDatabase db = database();
    QString sql = QStringLiteral(R"SQL(
        SELECT substr(created_at, 1, 10) AS day_iso,
               COUNT(*) AS orders_cnt,
               COALESCE(SUM(total_amount), 0.0) AS rev,
               COALESCE(SUM(CASE WHEN has_cost_data = 1 THEN estimated_profit ELSE 0.0 END), 0.0) AS prof
        FROM sales
        WHERE 1=1
    )SQL");
    if (!fromIsoDate.isEmpty()) {
        sql += QStringLiteral(" AND substr(created_at, 1, 10) >= :fromDate");
    }
    if (!toIsoDate.isEmpty()) {
        sql += QStringLiteral(" AND substr(created_at, 1, 10) <= :toDate");
    }
    sql += QStringLiteral(" GROUP BY day_iso ORDER BY day_iso DESC");

    QSqlQuery q(db);
    q.prepare(sql);
    if (!fromIsoDate.isEmpty()) {
        q.bindValue(QStringLiteral(":fromDate"), fromIsoDate);
    }
    if (!toIsoDate.isEmpty()) {
        q.bindValue(QStringLiteral(":toDate"), toIsoDate);
    }
    if (!execPrepared(q, outError)) {
        return list;
    }

    while (q.next()) {
        Models::DailyMetric dm;
        dm.isoDate = q.value(0).toString();
        dm.label = Utils::ArabicUtils::formatDisplayDate(dm.isoDate);
        dm.ordersCount = q.value(1).toInt();
        dm.revenue = q.value(2).toDouble();
        dm.profit = q.value(3).toDouble();
        list.append(dm);
    }
    return list;
}

QList<Models::MonthlyMetric> DatabaseManager::computeMonthlyReport(QString* outError) const {
    QList<Models::MonthlyMetric> list;
    QSqlDatabase db = database();
    QSqlQuery q(db);
    const QString sql = QStringLiteral(R"SQL(
        SELECT substr(created_at, 1, 7) AS ym,
               COUNT(*) AS orders_cnt,
               COALESCE(SUM(total_amount), 0.0) AS rev,
               COALESCE(SUM(CASE WHEN has_cost_data = 1 THEN estimated_profit ELSE 0.0 END), 0.0) AS prof
        FROM sales
        GROUP BY ym
        ORDER BY ym DESC
    )SQL");

    if (!execQuery(q, sql, outError)) {
        return list;
    }

    while (q.next()) {
        Models::MonthlyMetric mm;
        mm.yearMonth = q.value(0).toString();
        mm.label = mm.yearMonth;
        mm.ordersCount = q.value(1).toInt();
        mm.revenue = q.value(2).toDouble();
        mm.profit = q.value(3).toDouble();
        list.append(mm);
    }
    return list;
}

QList<Models::TopProductMetric> DatabaseManager::computeTopProductsReport(const QString& fromIsoDate, const QString& toIsoDate, int limit, QString* outError) const {
    QList<Models::TopProductMetric> list;
    QSqlDatabase db = database();

    QString sql = QStringLiteral(R"SQL(
        SELECT COALESCE(si.product_id, 0) AS pid,
               si.product_name,
               COALESCE(p.category, 'غير مصنف') AS cat,
               COALESCE(p.image_path, '') AS img,
               SUM(si.quantity) AS units,
               SUM(si.total_price) AS rev
        FROM sale_items si
        INNER JOIN sales s ON s.id = si.sale_id
        LEFT JOIN products p ON p.id = si.product_id
        WHERE 1=1
    )SQL");
    if (!fromIsoDate.isEmpty()) {
        sql += QStringLiteral(" AND substr(s.created_at, 1, 10) >= :fromDate");
    }
    if (!toIsoDate.isEmpty()) {
        sql += QStringLiteral(" AND substr(s.created_at, 1, 10) <= :toDate");
    }
    sql += QStringLiteral(" GROUP BY COALESCE(si.product_id, si.product_name), si.product_name ORDER BY units DESC, rev DESC LIMIT :lim");

    QSqlQuery q(db);
    q.prepare(sql);
    if (!fromIsoDate.isEmpty()) {
        q.bindValue(QStringLiteral(":fromDate"), fromIsoDate);
    }
    if (!toIsoDate.isEmpty()) {
        q.bindValue(QStringLiteral(":toDate"), toIsoDate);
    }
    q.bindValue(QStringLiteral(":lim"), limit);

    if (!execPrepared(q, outError)) {
        return list;
    }

    while (q.next()) {
        Models::TopProductMetric tm;
        tm.productId = q.value(0).toInt();
        tm.productName = q.value(1).toString();
        tm.category = q.value(2).toString();
        tm.imagePath = q.value(3).toString();
        tm.unitsSold = q.value(4).toInt();
        tm.revenue = q.value(5).toDouble();
        list.append(tm);
    }
    return list;
}

bool DatabaseManager::backupDatabase(const QString& destinationPath, QString* outError) {
    if (destinationPath.isEmpty()) {
        if (outError) {
            *outError = QStringLiteral("مسار النسخ الاحتياطي غير صالح.");
        }
        return false;
    }

    if (QFile::exists(destinationPath)) {
        QFile::remove(destinationPath);
    }

    QSqlDatabase db = database();
    QSqlQuery q(db);
    QString escaped = destinationPath;
    escaped.replace(QLatin1Char('\''), QStringLiteral("''"));
    if (q.exec(QStringLiteral("VACUUM INTO '%1'").arg(escaped))) {
        return true;
    }

    // Fallback: checkpoint WAL, close, copy, reopen
    q.exec(QStringLiteral("PRAGMA wal_checkpoint(TRUNCATE);"));
    close();
    const bool copied = QFile::copy(dbPath_, destinationPath);
    QString reopenErr;
    initialize(false, &reopenErr);
    if (!copied && outError) {
        *outError = QStringLiteral("تعذر إنشاء ملف النسخة الاحتياطية.");
    }
    return copied;
}

bool DatabaseManager::validateBackupSchema(const QString& candidateDbPath, QString* outError) const {
    const QString probeConn = connectionName_ + QStringLiteral("_probe");
    bool valid = false;
    {
        QSqlDatabase probe = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), probeConn);
        probe.setDatabaseName(candidateDbPath);
        if (probe.open()) {
            QSqlQuery q(probe);
            if (q.exec(QStringLiteral("SELECT name FROM sqlite_master WHERE type='table' AND name IN ('products','customers','sales','sale_items','inventory_movements')"))) {
                int count = 0;
                while (q.next()) {
                    ++count;
                }
                valid = (count == 5);
                if (!valid && outError) {
                    *outError = QStringLiteral("ملف النسخة الاحتياطية لا يحتوي على جداول النظام المطلوبة.");
                }
            } else if (outError) {
                *outError = QStringLiteral("الملف المختار ليس قاعدة بيانات SQLite صالحة.");
            }
            probe.close();
        } else if (outError) {
            *outError = QStringLiteral("تعذر فتح ملف النسخة الاحتياطية.");
        }
    }
    QSqlDatabase::removeDatabase(probeConn);
    return valid;
}

bool DatabaseManager::restoreDatabase(const QString& sourcePath, QString* outError) {
    if (!QFile::exists(sourcePath)) {
        if (outError) {
            *outError = QStringLiteral("ملف النسخة الاحتياطية غير موجود.");
        }
        return false;
    }
    if (!validateBackupSchema(sourcePath, outError)) {
        return false;
    }

    close();
    QFile::remove(dbPath_ + QStringLiteral("-wal"));
    QFile::remove(dbPath_ + QStringLiteral("-shm"));
    const QString safetyBackup = dbPath_ + QStringLiteral(".bak_temp");
    QFile::remove(safetyBackup);
    if (QFile::exists(dbPath_)) {
        QFile::copy(dbPath_, safetyBackup);
        QFile::remove(dbPath_);
    }

    if (!QFile::copy(sourcePath, dbPath_)) {
        if (QFile::exists(safetyBackup)) {
            QFile::copy(safetyBackup, dbPath_);
            QFile::remove(safetyBackup);
        }
        initialize(false, outError);
        if (outError) {
            *outError = QStringLiteral("فشل استعادة ملف قاعدة البيانات.");
        }
        return false;
    }

    QFile::remove(safetyBackup);
    return initialize(false, outError);
}

} // namespace FlowerShop::Storage
