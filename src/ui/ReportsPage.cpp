#include "ui/ReportsPage.hpp"
#include "ui/IconFactory.hpp"
#include "ui/ThemePalette.hpp"
#include "ui/UiHelpers.hpp"
#include "utils/ArabicUtils.hpp"

#include <QDate>
#include <QFileDialog>
#include <QFrame>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QMap>
#include <QPushButton>
#include <QTabWidget>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>

namespace FlowerShop::UI {

ReportsPage::ReportsPage(Services::ShopManager& manager, QWidget* parent)
    : QWidget(parent), manager_(manager) {
    setLayoutDirection(Qt::RightToLeft);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    root->setSpacing(14);

    // Filter & Export Bar
    auto* topCard = new QFrame(this);
    topCard->setProperty("card", true);
    auto* topLay = new QHBoxLayout(topCard);
    topLay->setContentsMargins(16, 12, 16, 12);
    topLay->setSpacing(10);

    useRangeCheck_ = new QCheckBox(QStringLiteral("تحديد فترة التقرير:"), topCard);
    fromDate_ = new QDateEdit(QDate::currentDate().addDays(-30), topCard);
    fromDate_->setLocale(QLocale::c());
    fromDate_->setCalendarPopup(true);
    fromDate_->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    fromDate_->setEnabled(false);

    toDate_ = new QDateEdit(QDate::currentDate(), topCard);
    toDate_->setLocale(QLocale::c());
    toDate_->setCalendarPopup(true);
    toDate_->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    toDate_->setEnabled(false);

    auto* last7Btn = new QPushButton(QStringLiteral("آخر 7 أيام"), topCard);
    last7Btn->setProperty("btnVariant", "softSage");
    last7Btn->setCursor(Qt::PointingHandCursor);

    auto* last30Btn = new QPushButton(QStringLiteral("آخر 30 يوم"), topCard);
    last30Btn->setProperty("btnVariant", "softSage");
    last30Btn->setCursor(Qt::PointingHandCursor);

    auto* allPeriodBtn = new QPushButton(QStringLiteral("كل الفترات"), topCard);
    allPeriodBtn->setCursor(Qt::PointingHandCursor);

    auto* exportBtn = new QPushButton(QStringLiteral("تصدير التقرير إلى CSV"), topCard);
    exportBtn->setProperty("btnVariant", "primary");
    exportBtn->setIcon(IconFactory::icon(AppIcon::Export, Qt::white, 16));
    exportBtn->setCursor(Qt::PointingHandCursor);

    topLay->addWidget(useRangeCheck_);
    topLay->addWidget(new QLabel(QStringLiteral("من:"), topCard));
    topLay->addWidget(fromDate_);
    topLay->addWidget(new QLabel(QStringLiteral("إلى:"), topCard));
    topLay->addWidget(toDate_);
    topLay->addWidget(last7Btn);
    topLay->addWidget(last30Btn);
    topLay->addWidget(allPeriodBtn);
    topLay->addStretch();
    topLay->addWidget(exportBtn);
    root->addWidget(topCard);

    // 4 Executive KPI Cards
    auto* kpiRow = new QHBoxLayout();
    kpiRow->setSpacing(14);

    revKpiCard_ = new StatCardWidget(
        QStringLiteral("إجمالي الإيرادات"),
        AppIcon::Currency,
        Theme::color(Theme::DarkSage),
        Theme::color(Theme::SoftSage),
        this);
    ordersKpiCard_ = new StatCardWidget(
        QStringLiteral("إجمالي المبيعات (الطلبات)"),
        AppIcon::Receipt,
        Theme::color(Theme::DarkBlushText),
        Theme::color(Theme::LightBlush),
        this);
    avgKpiCard_ = new StatCardWidget(
        QStringLiteral("متوسط قيمة الفاتورة"),
        AppIcon::TrendUp,
        Theme::color(Theme::PrimarySage),
        Theme::color(Theme::SoftSage),
        this);
    profitKpiCard_ = new StatCardWidget(
        QStringLiteral("صافي الربح التقديري"),
        AppIcon::TrendUp,
        Theme::color(Theme::Success),
        Theme::color(Theme::SoftSuccessBg),
        this);

    kpiRow->addWidget(revKpiCard_);
    kpiRow->addWidget(ordersKpiCard_);
    kpiRow->addWidget(avgKpiCard_);
    kpiRow->addWidget(profitKpiCard_);
    root->addLayout(kpiRow);

    // Chart + Tabbed Reports
    auto* chartCard = new QFrame(this);
    chartCard->setProperty("card", true);
    auto* chartLay = new QVBoxLayout(chartCard);
    chartLay->setContentsMargins(18, 14, 18, 14);
    chartLay->setSpacing(8);

    auto* chartHeader = new QHBoxLayout();
    auto* chartTitle = new QLabel(QStringLiteral("تحليل الإيرادات اليومية"), chartCard);
    chartTitle->setProperty("sectionTitle", true);
    auto* chartLegend = new QLabel(QStringLiteral("● الأعمدة: الإيرادات   |   ● المسار: الاتجاه"), chartCard);
    chartLegend->setProperty("muted", true);
    chartHeader->addWidget(chartTitle);
    chartHeader->addStretch();
    chartHeader->addWidget(chartLegend);
    chartLay->addLayout(chartHeader);

    chartWidget_ = new SalesChartWidget(chartCard);
    chartWidget_->setMinimumHeight(185);
    chartWidget_->setMaximumHeight(205);
    chartLay->addWidget(chartWidget_);
    root->addWidget(chartCard);

    auto* tabs = new QTabWidget(this);

    dailyTable_ = new QTableWidget(tabs);
    dailyTable_->setColumnCount(4);
    dailyTable_->setHorizontalHeaderLabels({
        QStringLiteral("التاريخ"),
        QStringLiteral("عدد الطلبات"),
        QStringLiteral("الإيرادات"),
        QStringLiteral("الأرباح المقدرة")
    });
    dailyTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    dailyTable_->setAlternatingRowColors(true);
    dailyTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    dailyTable_->verticalHeader()->setVisible(false);
    dailyTable_->verticalHeader()->setDefaultSectionSize(42);
    tabs->addTab(dailyTable_, QStringLiteral("المبيعات حسب التاريخ"));

    monthlyTable_ = new QTableWidget(tabs);
    monthlyTable_->setColumnCount(4);
    monthlyTable_->setHorizontalHeaderLabels({
        QStringLiteral("الشهر"),
        QStringLiteral("عدد الطلبات"),
        QStringLiteral("الإيرادات"),
        QStringLiteral("الأرباح المقدرة")
    });
    monthlyTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    monthlyTable_->setAlternatingRowColors(true);
    monthlyTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    monthlyTable_->verticalHeader()->setVisible(false);
    monthlyTable_->verticalHeader()->setDefaultSectionSize(42);
    tabs->addTab(monthlyTable_, QStringLiteral("التلخيص الشهري"));

    topProductsTable_ = new QTableWidget(tabs);
    topProductsTable_->setColumnCount(4);
    topProductsTable_->setHorizontalHeaderLabels({
        QStringLiteral("المنتج"),
        QStringLiteral("التصنيف"),
        QStringLiteral("الكمية المباعة"),
        QStringLiteral("إجمالي المبيعات")
    });
    topProductsTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    topProductsTable_->setAlternatingRowColors(true);
    topProductsTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    topProductsTable_->verticalHeader()->setVisible(false);
    topProductsTable_->verticalHeader()->setDefaultSectionSize(52);
    tabs->addTab(topProductsTable_, QStringLiteral("أكثر المنتجات مبيعاً"));

    inventoryStatsTable_ = new QTableWidget(tabs);
    inventoryStatsTable_->setColumnCount(5);
    inventoryStatsTable_->setHorizontalHeaderLabels({
        QStringLiteral("التصنيف"),
        QStringLiteral("عدد الأصناف"),
        QStringLiteral("إجمالي الوحدات"),
        QStringLiteral("تنبيهات (منخفض/نافد)"),
        QStringLiteral("القيمة البيعية للمخزون")
    });
    inventoryStatsTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    inventoryStatsTable_->setAlternatingRowColors(true);
    inventoryStatsTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    inventoryStatsTable_->verticalHeader()->setVisible(false);
    inventoryStatsTable_->verticalHeader()->setDefaultSectionSize(42);
    tabs->addTab(inventoryStatsTable_, QStringLiteral("إحصائيات المخزون"));

    root->addWidget(tabs, 1);

    connect(useRangeCheck_, &QCheckBox::toggled, this, [this](bool on) {
        fromDate_->setEnabled(on);
        toDate_->setEnabled(on);
        refresh();
    });
    connect(fromDate_, &QDateEdit::dateChanged, this, &ReportsPage::refresh);
    connect(toDate_, &QDateEdit::dateChanged, this, &ReportsPage::refresh);
    connect(last7Btn, &QPushButton::clicked, this, [this]() {
        useRangeCheck_->setChecked(true);
        fromDate_->setDate(QDate::currentDate().addDays(-6));
        toDate_->setDate(QDate::currentDate());
        refresh();
    });
    connect(last30Btn, &QPushButton::clicked, this, [this]() {
        useRangeCheck_->setChecked(true);
        fromDate_->setDate(QDate::currentDate().addDays(-29));
        toDate_->setDate(QDate::currentDate());
        refresh();
    });
    connect(allPeriodBtn, &QPushButton::clicked, this, [this]() {
        useRangeCheck_->setChecked(false);
        refresh();
    });
    connect(exportBtn, &QPushButton::clicked, this, &ReportsPage::onExportCsv);

    connect(&manager_, &Services::ShopManager::salesChanged, this, &ReportsPage::refresh);
    connect(&manager_, &Services::ShopManager::productsChanged, this, &ReportsPage::refresh);
    connect(&manager_, &Services::ShopManager::inventoryChanged, this, &ReportsPage::refresh);
    connect(&manager_, &Services::ShopManager::settingsChanged, this, &ReportsPage::refresh);
    connect(&manager_, &Services::ShopManager::dataReloaded, this, &ReportsPage::refresh);

    refresh();
}

void ReportsPage::refresh() {
    const QString fromIso = useRangeCheck_->isChecked() ? fromDate_->date().toString(Qt::ISODate) : QString();
    const QString toIso = useRangeCheck_->isChecked() ? toDate_->date().toString(Qt::ISODate) : QString();
    const auto settings = manager_.settings();
    const QString currency = settings.currency;

    const auto sales = manager_.getSales(fromIso, toIso);
    double totalRev = 0.0;
    double totalProfit = 0.0;
    bool hasCost = false;
    for (const auto& s : sales) {
        totalRev += s.totalAmount;
        if (s.hasCostData) {
            hasCost = true;
            totalProfit += s.estimatedProfit;
        }
    }
    const double avg = sales.isEmpty() ? 0.0 : totalRev / sales.size();

    revKpiCard_->setValue(Utils::ArabicUtils::formatCurrency(totalRev, currency), Theme::color(Theme::DarkSage));
    revKpiCard_->setSubtitle(useRangeCheck_->isChecked() ? QStringLiteral("خلال الفترة المحددة") : QStringLiteral("إجمالي المبيعات الكلي"));

    ordersKpiCard_->setValue(QString::number(sales.size()), Theme::color(Theme::DarkText));
    ordersKpiCard_->setSubtitle(QStringLiteral("فاتورة مكتملة"));

    avgKpiCard_->setValue(Utils::ArabicUtils::formatCurrency(avg, currency), Theme::color(Theme::DarkText));
    avgKpiCard_->setSubtitle(QStringLiteral("متوسط قيمة الطلب"));

    if (hasCost) {
        profitKpiCard_->setValue(Utils::ArabicUtils::formatCurrency(totalProfit, currency), Theme::color(Theme::SuccessText));
        profitKpiCard_->setSubtitle(QStringLiteral("هامش الربح: %1%")
                                        .arg(totalRev > 0.0 ? QString::number(std::round((totalProfit / totalRev) * 100.0)) : QStringLiteral("0")));
    } else {
        profitKpiCard_->setValue(QStringLiteral("غير متوفر"), Theme::color(Theme::DarkSage));
        profitKpiCard_->setSubtitle(QStringLiteral("أضف التكلفة للمنتجات"));
    }

    const auto daily = manager_.getDailyReport(fromIso, toIso);
    dailyTable_->setRowCount(0);
    for (int i = 0; i < daily.size(); ++i) {
        const auto& d = daily.at(i);
        dailyTable_->insertRow(i);
        dailyTable_->setItem(i, 0, new QTableWidgetItem(d.label));
        auto* ordItem = new QTableWidgetItem(QString::number(d.ordersCount));
        ordItem->setTextAlignment(Qt::AlignCenter);
        dailyTable_->setItem(i, 1, ordItem);
        auto* revItem = new QTableWidgetItem(Utils::ArabicUtils::formatCurrency(d.revenue, currency));
        revItem->setForeground(Theme::color(Theme::DarkSage));
        dailyTable_->setItem(i, 2, revItem);
        auto* profItem = new QTableWidgetItem(Utils::ArabicUtils::formatCurrency(d.profit, currency));
        profItem->setForeground(Theme::color(Theme::SuccessText));
        dailyTable_->setItem(i, 3, profItem);
    }
    dailyTable_->resizeColumnsToContents();
    dailyTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);

    QList<Models::DailyMetric> chartList = daily;
    std::reverse(chartList.begin(), chartList.end());
    for (auto& dm : chartList) {
        dm.label = dm.isoDate.mid(5);
    }
    chartWidget_->setData(chartList, currency);

    const auto monthly = manager_.getMonthlyReport();
    monthlyTable_->setRowCount(0);
    for (int i = 0; i < monthly.size(); ++i) {
        const auto& m = monthly.at(i);
        monthlyTable_->insertRow(i);
        monthlyTable_->setItem(i, 0, new QTableWidgetItem(m.label));
        auto* ordItem = new QTableWidgetItem(QString::number(m.ordersCount));
        ordItem->setTextAlignment(Qt::AlignCenter);
        monthlyTable_->setItem(i, 1, ordItem);
        auto* revItem = new QTableWidgetItem(Utils::ArabicUtils::formatCurrency(m.revenue, currency));
        revItem->setForeground(Theme::color(Theme::DarkSage));
        monthlyTable_->setItem(i, 2, revItem);
        auto* profItem = new QTableWidgetItem(Utils::ArabicUtils::formatCurrency(m.profit, currency));
        profItem->setForeground(Theme::color(Theme::SuccessText));
        monthlyTable_->setItem(i, 3, profItem);
    }
    monthlyTable_->resizeColumnsToContents();
    monthlyTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);

    const auto top = manager_.getTopProductsReport(fromIso, toIso, 30);
    topProductsTable_->setRowCount(0);
    for (int i = 0; i < top.size(); ++i) {
        const auto& t = top.at(i);
        topProductsTable_->insertRow(i);

        auto* prodWrap = new QWidget(topProductsTable_);
        auto* pl = new QHBoxLayout(prodWrap);
        pl->setContentsMargins(6, 4, 6, 4);
        pl->setSpacing(10);
        auto* thumb = new QLabel(prodWrap);
        thumb->setFixedSize(36, 36);
        thumb->setPixmap(UiHelpers::loadProductPixmap(t.imagePath, manager_.appRoot(), 36, 36, 8));
        auto* nameLbl = new QLabel(t.productName, prodWrap);
        nameLbl->setStyleSheet(QStringLiteral("font-weight: 700; color: %1;").arg(Theme::DarkText));
        pl->addWidget(thumb);
        pl->addWidget(nameLbl, 1);
        topProductsTable_->setCellWidget(i, 0, prodWrap);

        topProductsTable_->setItem(i, 1, new QTableWidgetItem(t.category));
        auto* qtyItem = new QTableWidgetItem(QString::number(t.unitsSold));
        qtyItem->setTextAlignment(Qt::AlignCenter);
        topProductsTable_->setItem(i, 2, qtyItem);
        auto* revItem = new QTableWidgetItem(Utils::ArabicUtils::formatCurrency(t.revenue, currency));
        revItem->setForeground(Theme::color(Theme::DarkSage));
        QFont rf = revItem->font();
        rf.setBold(true);
        revItem->setFont(rf);
        topProductsTable_->setItem(i, 3, revItem);
    }
    topProductsTable_->resizeColumnsToContents();
    topProductsTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);

    // Inventory Statistics per category from actual product records
    struct CatAgg {
        int itemsCount = 0;
        int totalUnits = 0;
        int alertsCount = 0;
        double stockValue = 0.0;
    };
    QMap<QString, CatAgg> catStats;
    const auto allProds = manager_.queryProducts(
        QString(), QString(), Services::StockFilter::All, Services::ProductSortOrder::DefaultIdAsc, false);
    for (std::size_t i = 0; i < allProds.size(); ++i) {
        const auto& p = allProds[i];
        auto& agg = catStats[p.category];
        agg.itemsCount += 1;
        agg.totalUnits += p.quantity;
        if (p.isOutOfStock() || p.isLowStock(settings.lowStockThreshold)) {
            agg.alertsCount += 1;
        }
        agg.stockValue += p.price * p.quantity;
    }

    inventoryStatsTable_->setRowCount(0);
    int r = 0;
    for (auto it = catStats.cbegin(); it != catStats.cend(); ++it, ++r) {
        inventoryStatsTable_->insertRow(r);
        inventoryStatsTable_->setItem(r, 0, new QTableWidgetItem(it.key()));

        auto* cItem = new QTableWidgetItem(QString::number(it.value().itemsCount));
        cItem->setTextAlignment(Qt::AlignCenter);
        inventoryStatsTable_->setItem(r, 1, cItem);

        auto* uItem = new QTableWidgetItem(QString::number(it.value().totalUnits));
        uItem->setTextAlignment(Qt::AlignCenter);
        inventoryStatsTable_->setItem(r, 2, uItem);

        auto* aItem = new QTableWidgetItem(QString::number(it.value().alertsCount));
        aItem->setTextAlignment(Qt::AlignCenter);
        aItem->setForeground(Theme::color(it.value().alertsCount > 0 ? Theme::DangerText : Theme::SuccessText));
        inventoryStatsTable_->setItem(r, 3, aItem);

        auto* vItem = new QTableWidgetItem(Utils::ArabicUtils::formatCurrency(it.value().stockValue, currency));
        vItem->setForeground(Theme::color(Theme::DarkSage));
        QFont vf = vItem->font();
        vf.setBold(true);
        vItem->setFont(vf);
        inventoryStatsTable_->setItem(r, 4, vItem);
    }
    inventoryStatsTable_->resizeColumnsToContents();
    inventoryStatsTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
}

void ReportsPage::onExportCsv() {
    const QString path = QFileDialog::getSaveFileName(
        this,
        QStringLiteral("حفظ تقرير المبيعات بصيغة CSV"),
        QStringLiteral("تقرير_المبيعات_%1.csv").arg(QDate::currentDate().toString(QStringLiteral("yyyyMMdd"))),
        QStringLiteral("ملفات CSV (*.csv)"));
    if (path.isEmpty()) {
        return;
    }

    const QString fromIso = useRangeCheck_->isChecked() ? fromDate_->date().toString(Qt::ISODate) : QString();
    const QString toIso = useRangeCheck_->isChecked() ? toDate_->date().toString(Qt::ISODate) : QString();
    QString err;
    if (!manager_.exportReportToCsv(path, fromIso, toIso, &err)) {
        UiHelpers::showErrorArabic(this, QStringLiteral("خطأ في التصدير"), err);
        return;
    }
    UiHelpers::showInfoArabic(this, QStringLiteral("تم التصدير بنجاح"), QStringLiteral("تم حفظ ملف التقرير بصيغة CSV متوافق مع Excel العربي."));
}

} // namespace FlowerShop::UI
