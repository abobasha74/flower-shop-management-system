#include "ui/DashboardPage.hpp"
#include "ui/IconFactory.hpp"
#include "ui/ReceiptDialog.hpp"
#include "ui/StockAdjustDialog.hpp"
#include "ui/ThemePalette.hpp"
#include "ui/UiHelpers.hpp"
#include "utils/ArabicUtils.hpp"

#include <QFrame>
#include <QGridLayout>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <algorithm>

namespace FlowerShop::UI {

DashboardPage::DashboardPage(Services::ShopManager& manager, QWidget* parent)
    : QWidget(parent), manager_(manager) {
    setLayoutDirection(Qt::RightToLeft);

    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);

    auto* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);

    auto* container = new QWidget(scroll);
    container->setObjectName(QStringLiteral("scrollContents"));
    auto* root = new QVBoxLayout(container);
    root->setContentsMargins(20, 16, 20, 20);
    root->setSpacing(14);

    // Quick Action Bar
    auto* quickCard = new QFrame(container);
    quickCard->setProperty("card", true);
    auto* quickRow = new QHBoxLayout(quickCard);
    quickRow->setContentsMargins(14, 10, 14, 10);
    quickRow->setSpacing(8);

    auto* quickTitle = new QLabel(QStringLiteral("إجراءات سريعة:"), quickCard);
    quickTitle->setProperty("sectionTitle", true);
    quickRow->addWidget(quickTitle);

    auto addQuickBtn = [&](const QString& text, AppIcon ic, const char* variant, const QColor& iconColor, auto slotFn) {
        auto* btn = new QPushButton(text, quickCard);
        btn->setProperty("btnVariant", variant);
        btn->setProperty("compact", true);
        btn->setIcon(IconFactory::icon(ic, iconColor, 14));
        btn->setCursor(Qt::PointingHandCursor);
        connect(btn, &QPushButton::clicked, this, slotFn);
        quickRow->addWidget(btn);
    };

    addQuickBtn(QStringLiteral("بيع جديد"), AppIcon::Pos, "primary", Qt::white, [this]() {
        emit navigateToPage(2);
    });
    addQuickBtn(QStringLiteral("إضافة منتج"), AppIcon::Plus, "softSage", Theme::color(Theme::DarkSage), [this]() {
        emit quickAddProductRequested();
    });
    addQuickBtn(QStringLiteral("إضافة عميل"), AppIcon::Customers, "softBlush", Theme::color(Theme::DarkBlushText), [this]() {
        emit quickAddCustomerRequested();
    });
    addQuickBtn(QStringLiteral("تحديث المخزون"), AppIcon::Inventory, "darkSage", Qt::white, [this]() {
        emit navigateToPage(3);
    });
    addQuickBtn(QStringLiteral("التقارير المالية"), AppIcon::Reports, "blush", Theme::color(Theme::DarkText), [this]() {
        emit navigateToPage(6);
    });
    quickRow->addStretch();
    root->addWidget(quickCard);

    // 6 Executive KPI Cards (3 x 2)
    auto* kpiGrid = new QGridLayout();
    kpiGrid->setSpacing(14);

    revenueCard_ = new StatCardWidget(
        QStringLiteral("إجمالي المبيعات"),
        AppIcon::Currency,
        Theme::color(Theme::DarkSage),
        Theme::color(Theme::SoftSage),
        container);
    ordersCard_ = new StatCardWidget(
        QStringLiteral("عدد الطلبات"),
        AppIcon::Receipt,
        Theme::color(Theme::DarkBlushText),
        Theme::color(Theme::LightBlush),
        container);
    totalProductsCard_ = new StatCardWidget(
        QStringLiteral("عدد المنتجات"),
        AppIcon::Products,
        Theme::color(Theme::PrimarySage),
        Theme::color(Theme::SoftSage),
        container);
    customersCard_ = new StatCardWidget(
        QStringLiteral("عدد العملاء"),
        AppIcon::Customers,
        Theme::color(Theme::DarkSage),
        Theme::color(Theme::SoftSage),
        container);
    lowStockCard_ = new StatCardWidget(
        QStringLiteral("المنتجات منخفضة المخزون"),
        AppIcon::Alert,
        Theme::color(Theme::Warning),
        Theme::color(Theme::SoftWarningBg),
        container);
    profitCard_ = new StatCardWidget(
        QStringLiteral("صافي الأرباح التقديرية"),
        AppIcon::TrendUp,
        Theme::color(Theme::Success),
        Theme::color(Theme::SoftSuccessBg),
        container);

    kpiGrid->addWidget(revenueCard_, 0, 0);
    kpiGrid->addWidget(ordersCard_, 0, 1);
    kpiGrid->addWidget(totalProductsCard_, 0, 2);
    kpiGrid->addWidget(customersCard_, 1, 0);
    kpiGrid->addWidget(lowStockCard_, 1, 1);
    kpiGrid->addWidget(profitCard_, 1, 2);
    root->addLayout(kpiGrid);

    // Middle Row: Chart (3/5) + Best-selling Bouquets (2/5)
    auto* midRow = new QHBoxLayout();
    midRow->setSpacing(16);

    auto* chartCard = new QFrame(container);
    chartCard->setProperty("card", true);
    auto* chartLayout = new QVBoxLayout(chartCard);
    chartLayout->setContentsMargins(18, 16, 18, 16);
    chartLayout->setSpacing(10);

    auto* chartHeader = new QHBoxLayout();
    auto* chartTitle = new QLabel(QStringLiteral("إحصائيات المبيعات اليومية (آخر 7 أيام)"), chartCard);
    chartTitle->setProperty("sectionTitle", true);
    auto* chartLegend = new QLabel(QStringLiteral("● الأعمدة: الإيرادات   |   ● المسار: الاتجاه"), chartCard);
    chartLegend->setProperty("muted", true);
    chartHeader->addWidget(chartTitle);
    chartHeader->addStretch();
    chartHeader->addWidget(chartLegend);
    chartLayout->addLayout(chartHeader);

    chartWidget_ = new SalesChartWidget(chartCard);
    chartLayout->addWidget(chartWidget_, 1);
    midRow->addWidget(chartCard, 3);

    auto* topCard = new QFrame(container);
    topCard->setProperty("card", true);
    auto* topOuter = new QVBoxLayout(topCard);
    topOuter->setContentsMargins(18, 16, 18, 16);
    topOuter->setSpacing(10);

    auto* topHeader = new QHBoxLayout();
    auto* topTitle = new QLabel(QStringLiteral("أكثر الباقات مبيعاً"), topCard);
    topTitle->setProperty("sectionTitle", true);
    auto* topBadge = new QLabel(QStringLiteral("الأعلى طلباً"), topCard);
    topBadge->setProperty("badge", "blush");
    topHeader->addWidget(topTitle);
    topHeader->addStretch();
    topHeader->addWidget(topBadge);
    topOuter->addLayout(topHeader);

    topProductsHost_ = new QWidget(topCard);
    topProductsLayout_ = new QVBoxLayout(topProductsHost_);
    topProductsLayout_->setContentsMargins(0, 0, 0, 0);
    topProductsLayout_->setSpacing(8);
    topOuter->addWidget(topProductsHost_);
    topOuter->addStretch();
    midRow->addWidget(topCard, 2);

    root->addLayout(midRow);

    // Bottom Row: Recent Sales Table (3/5) + Low Stock Alerts (2/5)
    auto* bottomRow = new QHBoxLayout();
    bottomRow->setSpacing(16);

    auto* salesCard = new QFrame(container);
    salesCard->setProperty("card", true);
    auto* salesLayout = new QVBoxLayout(salesCard);
    salesLayout->setContentsMargins(18, 16, 18, 16);
    salesLayout->setSpacing(10);

    auto* salesHeader = new QHBoxLayout();
    auto* salesTitle = new QLabel(QStringLiteral("أحدث المبيعات"), salesCard);
    salesTitle->setProperty("sectionTitle", true);
    auto* viewAllSalesBtn = new QPushButton(QStringLiteral("عرض كل السجل"), salesCard);
    viewAllSalesBtn->setProperty("btnVariant", "softSage");
    viewAllSalesBtn->setCursor(Qt::PointingHandCursor);
    connect(viewAllSalesBtn, &QPushButton::clicked, this, [this]() { emit navigateToPage(5); });
    salesHeader->addWidget(salesTitle);
    salesHeader->addStretch();
    salesHeader->addWidget(viewAllSalesBtn);
    salesLayout->addLayout(salesHeader);

    recentSalesTable_ = new QTableWidget(salesCard);
    recentSalesTable_->setColumnCount(5);
    recentSalesTable_->setHorizontalHeaderLabels({
        QStringLiteral("رقم الفاتورة"),
        QStringLiteral("العميل"),
        QStringLiteral("التاريخ"),
        QStringLiteral("الإجمالي"),
        QStringLiteral("الإيصال")
    });
    recentSalesTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    recentSalesTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
    recentSalesTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    recentSalesTable_->setAlternatingRowColors(true);
    recentSalesTable_->verticalHeader()->setVisible(false);
    recentSalesTable_->verticalHeader()->setDefaultSectionSize(44);
    recentSalesTable_->setMinimumHeight(250);
    salesLayout->addWidget(recentSalesTable_);
    bottomRow->addWidget(salesCard, 3);

    auto* alertsCard = new QFrame(container);
    alertsCard->setProperty("card", true);
    auto* alertsOuter = new QVBoxLayout(alertsCard);
    alertsOuter->setContentsMargins(18, 16, 18, 16);
    alertsOuter->setSpacing(10);

    auto* alertsHeader = new QHBoxLayout();
    auto* alertsTitle = new QLabel(QStringLiteral("تنبيهات المخزون"), alertsCard);
    alertsTitle->setProperty("sectionTitle", true);
    auto* invBtn = new QPushButton(QStringLiteral("إدارة المخزون"), alertsCard);
    invBtn->setProperty("btnVariant", "softSage");
    invBtn->setCursor(Qt::PointingHandCursor);
    connect(invBtn, &QPushButton::clicked, this, [this]() { emit navigateToPage(3); });
    alertsHeader->addWidget(alertsTitle);
    alertsHeader->addStretch();
    alertsHeader->addWidget(invBtn);
    alertsOuter->addLayout(alertsHeader);

    lowStockHost_ = new QWidget(alertsCard);
    lowStockLayout_ = new QVBoxLayout(lowStockHost_);
    lowStockLayout_->setContentsMargins(0, 0, 0, 0);
    lowStockLayout_->setSpacing(8);
    alertsOuter->addWidget(lowStockHost_);
    alertsOuter->addStretch();
    bottomRow->addWidget(alertsCard, 2);

    root->addLayout(bottomRow);

    scroll->setWidget(container);
    outer->addWidget(scroll);

    connect(&manager_, &Services::ShopManager::productsChanged, this, &DashboardPage::refresh);
    connect(&manager_, &Services::ShopManager::salesChanged, this, &DashboardPage::refresh);
    connect(&manager_, &Services::ShopManager::customersChanged, this, &DashboardPage::refresh);
    connect(&manager_, &Services::ShopManager::pendingQueueChanged, this, &DashboardPage::refresh);
    connect(&manager_, &Services::ShopManager::settingsChanged, this, &DashboardPage::refresh);
    connect(&manager_, &Services::ShopManager::dataReloaded, this, &DashboardPage::refresh);

    refresh();
}

void DashboardPage::refresh() {
    const auto settings = manager_.settings();
    const auto stats = manager_.getDashboardStats();
    const auto customers = manager_.getCustomers();

    revenueCard_->setValue(
        Utils::ArabicUtils::formatCompactCurrency(stats.totalSalesRevenue, settings.currency),
        Theme::color(Theme::DarkSage));
    revenueCard_->setSubtitle(
        QStringLiteral("قيمة المخزون الحالي: %1")
            .arg(Utils::ArabicUtils::formatCompactCurrency(stats.totalInventoryValue, settings.currency)));

    ordersCard_->setValue(QString::number(stats.totalOrdersCount), Theme::color(Theme::DarkText));
    ordersCard_->setSubtitle(QStringLiteral("طلبات معلقة بالطابور: %1").arg(stats.pendingOrdersCount));

    totalProductsCard_->setValue(QString::number(stats.totalProducts), Theme::color(Theme::DarkText));
    totalProductsCard_->setSubtitle(
        QStringLiteral("متاح للبيع: %1  |  الوحدات: %2").arg(stats.availableProducts).arg(stats.totalInventoryUnits));

    customersCard_->setValue(QString::number(customers.size()), Theme::color(Theme::DarkSage));
    customersCard_->setSubtitle(QStringLiteral("عملاء مسجلون في الدليل"));

    const int alertsCount = stats.lowStockProducts + stats.outOfStockProducts;
    lowStockCard_->setValue(
        QString::number(alertsCount),
        Theme::color(alertsCount > 0 ? Theme::DangerText : Theme::SuccessText));
    lowStockCard_->setSubtitle(
        QStringLiteral("منخفض: %1  |  نافد: %2").arg(stats.lowStockProducts).arg(stats.outOfStockProducts));

    if (stats.hasCostData) {
        profitCard_->setValue(
            Utils::ArabicUtils::formatCompactCurrency(stats.totalProfit, settings.currency),
            Theme::color(Theme::SuccessText));
        profitCard_->setSubtitle(QStringLiteral("محسوب من بيانات التكلفة المسجلة"));
    } else {
        profitCard_->setValue(QStringLiteral("غير متوفر"), Theme::color(Theme::DarkSage));
        profitCard_->setSubtitle(QStringLiteral("أضف تكلفة الشراء للمنتجات لحساب الربح"));
    }

    chartWidget_->setData(stats.dailySales, settings.currency);

    // Best-selling Bouquets
    while (QLayoutItem* item = topProductsLayout_->takeAt(0)) {
        if (QWidget* w = item->widget()) {
            w->deleteLater();
        }
        delete item;
    }

    if (stats.topProducts.isEmpty()) {
        auto* emptyLbl = new QLabel(QStringLiteral("لا توجد مبيعات مسجلة بعد."), topProductsHost_);
        emptyLbl->setProperty("muted", true);
        topProductsLayout_->addWidget(emptyLbl);
    } else {
        for (int i = 0; i < stats.topProducts.size() && i < 5; ++i) {
            const auto& tp = stats.topProducts.at(i);
            auto* rowFrame = new QFrame(topProductsHost_);
            rowFrame->setProperty("softCard", true);
            auto* rowLay = new QHBoxLayout(rowFrame);
            rowLay->setContentsMargins(10, 8, 10, 8);
            rowLay->setSpacing(10);

            auto* rankLbl = new QLabel(QString::number(i + 1), rowFrame);
            rankLbl->setFixedSize(24, 24);
            rankLbl->setAlignment(Qt::AlignCenter);
            if (i == 0) {
                rankLbl->setStyleSheet(QStringLiteral(
                    "background-color: %1; color: %2; border: 1px solid #CFDACC; "
                    "border-radius: 12px; padding: 0px; font-size: 11px; font-weight: 800;")
                    .arg(Theme::SoftSage, Theme::DarkSage));
            } else if (i == 1) {
                rankLbl->setStyleSheet(QStringLiteral(
                    "background-color: %1; color: %2; border: 1px solid %3; "
                    "border-radius: 12px; padding: 0px; font-size: 11px; font-weight: 800;")
                    .arg(Theme::LightBlush, Theme::DarkBlushText, Theme::BlushPink));
            } else {
                rankLbl->setStyleSheet(QStringLiteral(
                    "background-color: %1; color: %2; border: 1px solid %3; "
                    "border-radius: 12px; padding: 0px; font-size: 11px; font-weight: 800;")
                    .arg(Theme::CreamBackground, Theme::DarkSage, Theme::Borders));
            }
            rowLay->addWidget(rankLbl);

            auto* thumb = new QLabel(rowFrame);
            thumb->setFixedSize(42, 42);
            thumb->setPixmap(UiHelpers::loadProductPixmap(tp.imagePath, manager_.appRoot(), 42, 42, 10));
            rowLay->addWidget(thumb);

            auto* infoCol = new QVBoxLayout();
            infoCol->setSpacing(2);
            auto* nameLbl = new QLabel(tp.productName, rowFrame);
            nameLbl->setStyleSheet(QStringLiteral("font-weight: 700; font-size: 13px; color: %1;").arg(Theme::DarkText));
            auto* subLbl = new QLabel(QStringLiteral("المباع: %1 وحدة").arg(tp.unitsSold), rowFrame);
            subLbl->setProperty("muted", true);
            infoCol->addWidget(nameLbl);
            infoCol->addWidget(subLbl);
            rowLay->addLayout(infoCol, 1);

            auto* revLbl = new QLabel(Utils::ArabicUtils::formatCompactCurrency(tp.revenue, settings.currency), rowFrame);
            revLbl->setStyleSheet(QStringLiteral("font-weight: 800; color: %1; font-size: 13px;").arg(Theme::DarkSage));
            rowLay->addWidget(revLbl);

            topProductsLayout_->addWidget(rowFrame);
        }
    }

    // Recent Sales Table
    const QList<Models::Sale> sales = manager_.getSales();
    recentSalesTable_->setRowCount(0);
    const int limit = std::min<int>(6, sales.size());
    for (int i = 0; i < limit; ++i) {
        const auto& s = sales.at(i);
        recentSalesTable_->insertRow(i);
        recentSalesTable_->setItem(i, 0, new QTableWidgetItem(s.receiptNumber));
        recentSalesTable_->setItem(i, 1, new QTableWidgetItem(s.customerName));
        recentSalesTable_->setItem(i, 2, new QTableWidgetItem(Utils::ArabicUtils::formatDisplayDateTime(s.createdAt)));
        auto* totItem = new QTableWidgetItem(Utils::ArabicUtils::formatCompactCurrency(s.totalAmount, settings.currency));
        totItem->setForeground(Theme::color(Theme::DarkSage));
        QFont f = totItem->font();
        f.setBold(true);
        totItem->setFont(f);
        recentSalesTable_->setItem(i, 3, totItem);

        auto* btnWrap = new QWidget(recentSalesTable_);
        auto* btnLay = new QHBoxLayout(btnWrap);
        btnLay->setContentsMargins(4, 3, 4, 3);
        auto* viewBtn = new QPushButton(QStringLiteral("عرض"), btnWrap);
        viewBtn->setProperty("btnVariant", "softSage");
        viewBtn->setProperty("compact", true);
        viewBtn->setMinimumWidth(58);
        viewBtn->setCursor(Qt::PointingHandCursor);
        const int saleId = s.id;
        connect(viewBtn, &QPushButton::clicked, this, [this, saleId]() {
            const auto saleOpt = manager_.getSaleById(saleId);
            if (saleOpt.has_value()) {
                ReceiptDialog dlg(*saleOpt, manager_.settings(), manager_.appRoot(), this);
                dlg.exec();
            }
        });
        btnLay->addWidget(viewBtn);
        btnWrap->setMinimumWidth(72);
        recentSalesTable_->setCellWidget(i, 4, btnWrap);
    }
    recentSalesTable_->resizeColumnsToContents();
    recentSalesTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    recentSalesTable_->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Fixed);
    recentSalesTable_->setColumnWidth(4, 80);

    // Low Stock Alerts
    while (QLayoutItem* item = lowStockLayout_->takeAt(0)) {
        if (QWidget* w = item->widget()) {
            w->deleteLater();
        }
        delete item;
    }

    const auto lowItems = manager_.queryProducts(
        QString(), QString(), Services::StockFilter::LowStockOnly, Services::ProductSortOrder::StockAsc, false);
    const auto outItems = manager_.queryProducts(
        QString(), QString(), Services::StockFilter::OutOfStockOnly, Services::ProductSortOrder::StockAsc, false);

    if (lowItems.isEmpty() && outItems.isEmpty()) {
        auto* okLbl = new QLabel(QStringLiteral("ممتاز! جميع الباقات والمنتجات متوفرة بكميات كافية."), lowStockHost_);
        okLbl->setProperty("badge", "success");
        okLbl->setWordWrap(true);
        lowStockLayout_->addWidget(okLbl);
    } else {
        auto appendAlertRow = [&](const Models::Product& p) {
            auto* rowFrame = new QFrame(lowStockHost_);
            rowFrame->setProperty("softCard", true);
            auto* rowLay = new QHBoxLayout(rowFrame);
            rowLay->setContentsMargins(10, 8, 10, 8);
            rowLay->setSpacing(10);

            auto* thumb = new QLabel(rowFrame);
            thumb->setFixedSize(36, 36);
            thumb->setPixmap(UiHelpers::loadProductPixmap(p.imagePath, manager_.appRoot(), 36, 36, 8));
            rowLay->addWidget(thumb);

            auto* infoCol = new QVBoxLayout();
            infoCol->setSpacing(2);
            auto* nameLbl = new QLabel(p.name, rowFrame);
            nameLbl->setStyleSheet(QStringLiteral("font-weight: 700; font-size: 13px; color: %1;").arg(Theme::DarkText));
            auto* badge = new QLabel(p.isOutOfStock() ? QStringLiteral("نافد المخزون") : QStringLiteral("متبقي %1 فقط").arg(p.quantity), rowFrame);
            badge->setProperty("badge", p.isOutOfStock() ? "danger" : "warning");
            infoCol->addWidget(nameLbl);
            infoCol->addWidget(badge, 0, Qt::AlignRight);
            rowLay->addLayout(infoCol, 1);

            auto* restockBtn = new QPushButton(QStringLiteral("توريد"), rowFrame);
            restockBtn->setProperty("btnVariant", "primary");
            restockBtn->setCursor(Qt::PointingHandCursor);
            const int pid = p.id;
            connect(restockBtn, &QPushButton::clicked, this, [this, pid]() {
                const auto prodOpt = manager_.findProductByIdBst(pid);
                if (!prodOpt.has_value()) {
                    return;
                }
                StockAdjustDialog dlg(*prodOpt, this);
                if (dlg.exec() == QDialog::Accepted) {
                    QString err;
                    if (!manager_.adjustStock(pid, dlg.newQuantity(), dlg.movementType(), dlg.note(), &err)) {
                        UiHelpers::showErrorArabic(this, QStringLiteral("خطأ"), err);
                    } else {
                        UiHelpers::showToast(this, QStringLiteral("تم تحديث مخزون «%1» بنجاح").arg(prodOpt->name), ToastType::Success);
                    }
                }
            });

            rowLay->addWidget(restockBtn);
            lowStockLayout_->addWidget(rowFrame);
        };

        int shown = 0;
        for (std::size_t i = 0; i < outItems.size() && shown < 5; ++i, ++shown) {
            appendAlertRow(outItems[i]);
        }
        for (std::size_t i = 0; i < lowItems.size() && shown < 5; ++i, ++shown) {
            appendAlertRow(lowItems[i]);
        }
    }
}

} // namespace FlowerShop::UI
