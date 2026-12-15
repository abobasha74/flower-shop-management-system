#include "ui/InventoryPage.hpp"
#include "ui/IconFactory.hpp"
#include "ui/StockAdjustDialog.hpp"
#include "ui/ThemePalette.hpp"
#include "ui/UiHelpers.hpp"
#include "utils/ArabicUtils.hpp"

#include <QFrame>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTabWidget>
#include <QVBoxLayout>

namespace FlowerShop::UI {

InventoryPage::InventoryPage(Services::ShopManager& manager, QWidget* parent)
    : QWidget(parent), manager_(manager) {
    setLayoutDirection(Qt::RightToLeft);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    root->setSpacing(14);

    // 4 Inventory KPI Summary Cards
    auto* kpiRow = new QHBoxLayout();
    kpiRow->setSpacing(14);

    totalUnitsCard_ = new StatCardWidget(
        QStringLiteral("إجمالي الوحدات بالمخزون"),
        AppIcon::Inventory,
        Theme::color(Theme::DarkSage),
        Theme::color(Theme::SoftSage),
        this);
    availCountCard_ = new StatCardWidget(
        QStringLiteral("منتجات متوفرة بكفاية"),
        AppIcon::Check,
        Theme::color(Theme::Success),
        Theme::color(Theme::SoftSuccessBg),
        this);
    lowCountCard_ = new StatCardWidget(
        QStringLiteral("مخزون منخفض (تنبيه)"),
        AppIcon::Alert,
        Theme::color(Theme::Warning),
        Theme::color(Theme::SoftWarningBg),
        this);
    outCountCard_ = new StatCardWidget(
        QStringLiteral("نفد من المخزون"),
        AppIcon::Alert,
        Theme::color(Theme::Danger),
        Theme::color(Theme::SoftDangerBg),
        this);

    kpiRow->addWidget(totalUnitsCard_);
    kpiRow->addWidget(availCountCard_);
    kpiRow->addWidget(lowCountCard_);
    kpiRow->addWidget(outCountCard_);
    root->addLayout(kpiRow);

    // Filter Toolbar Card
    auto* topCard = new QFrame(this);
    topCard->setProperty("card", true);
    auto* topLay = new QHBoxLayout(topCard);
    topLay->setContentsMargins(16, 12, 16, 12);
    topLay->setSpacing(12);

    searchEdit_ = new QLineEdit(topCard);
    searchEdit_->setPlaceholderText(QStringLiteral("ابحث باسم المنتج أو #المعرف..."));
    searchEdit_->setClearButtonEnabled(true);
    searchEdit_->addAction(
        IconFactory::icon(AppIcon::Search, Theme::color(Theme::SecondaryText), 14),
        QLineEdit::LeadingPosition);

    statusFilterCombo_ = new QComboBox(topCard);
    statusFilterCombo_->setMinimumWidth(170);
    statusFilterCombo_->addItem(QStringLiteral("كل المخزون"), static_cast<int>(Services::StockFilter::All));
    statusFilterCombo_->addItem(QStringLiteral("متوفر"), static_cast<int>(Services::StockFilter::AvailableOnly));
    statusFilterCombo_->addItem(QStringLiteral("مخزون منخفض"), static_cast<int>(Services::StockFilter::LowStockOnly));
    statusFilterCombo_->addItem(QStringLiteral("نفد المخزون"), static_cast<int>(Services::StockFilter::OutOfStockOnly));

    topLay->addWidget(searchEdit_, 2);
    topLay->addWidget(statusFilterCombo_, 1);
    root->addWidget(topCard);

    auto* tabs = new QTabWidget(this);

    // Tab 1: Current Inventory & Quick Adjustments
    auto* stockTab = new QWidget(tabs);
    auto* stockLay = new QVBoxLayout(stockTab);
    stockLay->setContentsMargins(14, 14, 14, 14);

    stockTable_ = new QTableWidget(stockTab);
    stockTable_->setColumnCount(7);
    stockTable_->setHorizontalHeaderLabels({
        QStringLiteral("المعرف"),
        QStringLiteral("المنتج"),
        QStringLiteral("التصنيف"),
        QStringLiteral("الكمية الحالية"),
        QStringLiteral("حد التنبيه"),
        QStringLiteral("حالة المخزون"),
        QStringLiteral("تحديث المخزون")
    });
    stockTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    stockTable_->setAlternatingRowColors(true);
    stockTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    stockTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
    stockTable_->verticalHeader()->setVisible(false);
    stockTable_->verticalHeader()->setDefaultSectionSize(56);
    stockLay->addWidget(stockTable_);
    tabs->addTab(stockTab, QStringLiteral("حالة المخزون والتنبيهات"));

    // Tab 2: Inventory Movements History
    auto* histTab = new QWidget(tabs);
    auto* histLay = new QVBoxLayout(histTab);
    histLay->setContentsMargins(14, 14, 14, 14);

    movementsTable_ = new QTableWidget(histTab);
    movementsTable_->setColumnCount(7);
    movementsTable_->setHorizontalHeaderLabels({
        QStringLiteral("التاريخ والوقت"),
        QStringLiteral("المنتج"),
        QStringLiteral("نوع الحركة"),
        QStringLiteral("التغير"),
        QStringLiteral("الرصيد قبل"),
        QStringLiteral("الرصيد بعد"),
        QStringLiteral("ملاحظات")
    });
    movementsTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    movementsTable_->horizontalHeader()->setSectionResizeMode(6, QHeaderView::Stretch);
    movementsTable_->setAlternatingRowColors(true);
    movementsTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    movementsTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
    movementsTable_->verticalHeader()->setVisible(false);
    movementsTable_->verticalHeader()->setDefaultSectionSize(44);
    histLay->addWidget(movementsTable_);
    tabs->addTab(histTab, QStringLiteral("سجل حركات المخزون"));

    root->addWidget(tabs, 1);

    connect(searchEdit_, &QLineEdit::textChanged, this, &InventoryPage::refresh);
    connect(statusFilterCombo_, &QComboBox::currentIndexChanged, this, &InventoryPage::refresh);
    connect(&manager_, &Services::ShopManager::productsChanged, this, &InventoryPage::refresh);
    connect(&manager_, &Services::ShopManager::inventoryChanged, this, &InventoryPage::refresh);
    connect(&manager_, &Services::ShopManager::settingsChanged, this, &InventoryPage::refresh);
    connect(&manager_, &Services::ShopManager::dataReloaded, this, &InventoryPage::refresh);

    refresh();
}

void InventoryPage::refresh() {
    const auto stats = manager_.getDashboardStats();
    const auto settings = manager_.settings();

    totalUnitsCard_->setValue(QString::number(stats.totalInventoryUnits), Theme::color(Theme::DarkSage));
    totalUnitsCard_->setSubtitle(
        QStringLiteral("القيمة: %1").arg(Utils::ArabicUtils::formatCompactCurrency(stats.totalInventoryValue, settings.currency)));

    const int sufficient = std::max(0, stats.totalProducts - stats.lowStockProducts - stats.outOfStockProducts);
    availCountCard_->setValue(QString::number(sufficient), Theme::color(Theme::SuccessText));
    availCountCard_->setSubtitle(QStringLiteral("أعلى من حد التنبيه (%1)").arg(settings.lowStockThreshold));

    lowCountCard_->setValue(
        QString::number(stats.lowStockProducts),
        Theme::color(stats.lowStockProducts > 0 ? Theme::WarningText : Theme::SuccessText));
    lowCountCard_->setSubtitle(QStringLiteral("تحتاج إلى توريد قريباً"));

    outCountCard_->setValue(
        QString::number(stats.outOfStockProducts),
        Theme::color(stats.outOfStockProducts > 0 ? Theme::DangerText : Theme::SuccessText));
    outCountCard_->setSubtitle(QStringLiteral("متوقفة عن نقطة البيع"));

    populateStockTable();
    populateMovementsTable();
}

void InventoryPage::populateStockTable() {
    stockTable_->setRowCount(0);
    const auto filter = static_cast<Services::StockFilter>(statusFilterCombo_->currentData().toInt());
    const auto list = manager_.queryProducts(
        searchEdit_->text(), QString(), filter, Services::ProductSortOrder::StockAsc, false);
    const int threshold = manager_.settings().lowStockThreshold;

    for (std::size_t i = 0; i < list.size(); ++i) {
        const auto& p = list[i];
        const int r = static_cast<int>(i);
        stockTable_->insertRow(r);

        stockTable_->setItem(r, 0, new QTableWidgetItem(QStringLiteral("#%1").arg(p.id)));

        // Product cell with rounded thumbnail + name
        auto* prodWrap = new QWidget(stockTable_);
        auto* prodLay = new QHBoxLayout(prodWrap);
        prodLay->setContentsMargins(6, 4, 6, 4);
        prodLay->setSpacing(10);
        auto* thumb = new QLabel(prodWrap);
        thumb->setFixedSize(40, 40);
        thumb->setPixmap(UiHelpers::loadProductPixmap(p.imagePath, manager_.appRoot(), 40, 40, 8));
        auto* nameLbl = new QLabel(p.name, prodWrap);
        nameLbl->setStyleSheet(QStringLiteral("font-weight: 700; font-size: 13px; color: %1;").arg(Theme::DarkText));
        prodLay->addWidget(thumb);
        prodLay->addWidget(nameLbl, 1);
        stockTable_->setCellWidget(r, 1, prodWrap);

        stockTable_->setItem(r, 2, new QTableWidgetItem(p.category));

        auto* qtyItem = new QTableWidgetItem(QString::number(p.quantity));
        qtyItem->setTextAlignment(Qt::AlignCenter);
        QFont qf = qtyItem->font();
        qf.setBold(true);
        qtyItem->setFont(qf);
        stockTable_->setItem(r, 3, qtyItem);

        auto* thItem = new QTableWidgetItem(QString::number(threshold));
        thItem->setTextAlignment(Qt::AlignCenter);
        stockTable_->setItem(r, 4, thItem);

        QString statusText = QStringLiteral("متوفر");
        QString badge = QStringLiteral("success");
        if (p.isOutOfStock()) {
            statusText = QStringLiteral("نفد المخزون");
            badge = QStringLiteral("danger");
        } else if (p.isLowStock(threshold)) {
            statusText = QStringLiteral("مخزون منخفض");
            badge = QStringLiteral("warning");
        }

        auto* badgeWrap = new QWidget(stockTable_);
        auto* bl = new QHBoxLayout(badgeWrap);
        bl->setContentsMargins(6, 4, 6, 4);
        auto* lbl = new QLabel(statusText, badgeWrap);
        lbl->setProperty("badge", badge);
        lbl->setAlignment(Qt::AlignCenter);
        lbl->setMinimumWidth(lbl->sizeHint().width() + 26);
        bl->addWidget(lbl, 0, Qt::AlignCenter);
        badgeWrap->setMinimumWidth(lbl->minimumWidth() + 14);
        stockTable_->setCellWidget(r, 5, badgeWrap);

        auto* btnWrap = new QWidget(stockTable_);
        auto* btnLay = new QHBoxLayout(btnWrap);
        btnLay->setContentsMargins(4, 4, 4, 4);
        btnLay->setSpacing(6);

        auto* plus5Btn = new QPushButton(QStringLiteral("+5 توريد"), btnWrap);
        plus5Btn->setProperty("btnVariant", "primary");
        plus5Btn->setCursor(Qt::PointingHandCursor);
        connect(plus5Btn, &QPushButton::clicked, this, [this, id = p.id, curr = p.quantity, pname = p.name]() {
            QString err;
            if (!manager_.adjustStock(id, curr + 5, QStringLiteral("توريد"), QStringLiteral("توريد سريع +5 وحدات"), &err)) {
                UiHelpers::showErrorArabic(this, QStringLiteral("خطأ"), err);
            } else {
                UiHelpers::showToast(this, QStringLiteral("تم توريد +5 وحدات لمنتج «%1»").arg(pname), ToastType::Success);
            }
        });

        auto* adjBtn = new QPushButton(QStringLiteral("تعديل"), btnWrap);
        adjBtn->setProperty("btnVariant", "softSage");
        adjBtn->setIcon(IconFactory::icon(AppIcon::Edit, Theme::color(Theme::DarkSage), 14));
        adjBtn->setCursor(Qt::PointingHandCursor);
        connect(adjBtn, &QPushButton::clicked, this, [this, id = p.id]() {
            const auto prodOpt = manager_.findProductByIdBst(id);
            if (!prodOpt.has_value()) {
                return;
            }
            StockAdjustDialog dlg(*prodOpt, this);
            if (dlg.exec() == QDialog::Accepted) {
                QString err;
                if (!manager_.adjustStock(id, dlg.newQuantity(), dlg.movementType(), dlg.note(), &err)) {
                    UiHelpers::showErrorArabic(this, QStringLiteral("خطأ"), err);
                } else {
                    UiHelpers::showToast(this, QStringLiteral("تم تحديث مخزون «%1»").arg(prodOpt->name), ToastType::Success);
                }
            }
        });

        btnLay->addWidget(plus5Btn);
        btnLay->addWidget(adjBtn);
        stockTable_->setCellWidget(r, 6, btnWrap);
    }

    stockTable_->resizeColumnsToContents();
    stockTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    stockTable_->horizontalHeader()->setSectionResizeMode(6, QHeaderView::Fixed);
    stockTable_->setColumnWidth(6, 196);
    stockTable_->setColumnWidth(5, qMax(stockTable_->columnWidth(5), 126));
}

void InventoryPage::populateMovementsTable() {
    movementsTable_->setRowCount(0);
    const auto moves = manager_.getInventoryMovements(300);
    for (int i = 0; i < moves.size(); ++i) {
        const auto& m = moves.at(i);
        movementsTable_->insertRow(i);
        movementsTable_->setItem(i, 0, new QTableWidgetItem(Utils::ArabicUtils::formatDisplayDateTime(m.createdAt)));
        movementsTable_->setItem(i, 1, new QTableWidgetItem(m.productName));

        // Movement type badge
        QString mBadge = QStringLiteral("sage");
        if (m.movementType.contains(QStringLiteral("تالف")) || m.quantityChange < 0) {
            mBadge = m.movementType.contains(QStringLiteral("بيع")) ? QStringLiteral("darkSage") : QStringLiteral("danger");
        } else if (m.movementType.contains(QStringLiteral("توريد"))) {
            mBadge = QStringLiteral("success");
        } else {
            mBadge = QStringLiteral("blush");
        }
        auto* typeWrap = new QWidget(movementsTable_);
        auto* tl = new QHBoxLayout(typeWrap);
        tl->setContentsMargins(6, 4, 6, 4);
        auto* typeLbl = new QLabel(m.movementType, typeWrap);
        typeLbl->setProperty("badge", mBadge);
        typeLbl->setAlignment(Qt::AlignCenter);
        typeLbl->setMinimumWidth(typeLbl->sizeHint().width() + 24);
        tl->addWidget(typeLbl, 0, Qt::AlignCenter);
        typeWrap->setMinimumWidth(typeLbl->minimumWidth() + 14);
        movementsTable_->setCellWidget(i, 2, typeWrap);

        const QString chgText = (m.quantityChange > 0)
                                    ? QStringLiteral("+%1").arg(m.quantityChange)
                                    : QString::number(m.quantityChange);
        auto* chgItem = new QTableWidgetItem(chgText);
        chgItem->setForeground(Theme::color(m.quantityChange >= 0 ? Theme::SuccessText : Theme::DangerText));
        QFont cf = chgItem->font();
        cf.setBold(true);
        chgItem->setFont(cf);
        chgItem->setTextAlignment(Qt::AlignCenter);
        movementsTable_->setItem(i, 3, chgItem);

        auto* prevItem = new QTableWidgetItem(QString::number(m.previousQuantity));
        prevItem->setTextAlignment(Qt::AlignCenter);
        movementsTable_->setItem(i, 4, prevItem);

        auto* nextItem = new QTableWidgetItem(QString::number(m.newQuantity));
        nextItem->setTextAlignment(Qt::AlignCenter);
        movementsTable_->setItem(i, 5, nextItem);

        movementsTable_->setItem(i, 6, new QTableWidgetItem(m.note));
    }
    movementsTable_->resizeColumnsToContents();
    movementsTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    movementsTable_->horizontalHeader()->setSectionResizeMode(6, QHeaderView::Stretch);
}

} // namespace FlowerShop::UI
