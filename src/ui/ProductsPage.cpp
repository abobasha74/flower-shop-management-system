#include "ui/ProductsPage.hpp"
#include "ui/IconFactory.hpp"
#include "ui/ProductCardWidget.hpp"
#include "ui/ProductDialog.hpp"
#include "ui/StockAdjustDialog.hpp"
#include "ui/ThemePalette.hpp"
#include "ui/UiHelpers.hpp"
#include "utils/ArabicUtils.hpp"
#include "utils/PathUtils.hpp"

#include <QFileDialog>
#include <QFrame>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QScrollArea>
#include <QVBoxLayout>

namespace FlowerShop::UI {

ProductsPage::ProductsPage(Services::ShopManager& manager, QWidget* parent)
    : QWidget(parent), manager_(manager) {
    setLayoutDirection(Qt::RightToLeft);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    root->setSpacing(14);

    // Controls Toolbar Card
    auto* toolbarCard = new QFrame(this);
    toolbarCard->setProperty("card", true);
    auto* toolLay = new QHBoxLayout(toolbarCard);
    toolLay->setContentsMargins(16, 12, 16, 12);
    toolLay->setSpacing(10);

    searchEdit_ = new QLineEdit(toolbarCard);
    searchEdit_->setPlaceholderText(QStringLiteral("ابحث باسم الباقة أو #رقم_المعرف..."));
    searchEdit_->setClearButtonEnabled(true);
    searchEdit_->setMinimumWidth(160);
    searchEdit_->addAction(
        IconFactory::icon(AppIcon::Search, Theme::color(Theme::SecondaryText), 14),
        QLineEdit::LeadingPosition);

    categoryCombo_ = new QComboBox(toolbarCard);
    categoryCombo_->setMinimumWidth(120);

    stockFilterCombo_ = new QComboBox(toolbarCard);
    stockFilterCombo_->addItem(QStringLiteral("كل الحالات"), static_cast<int>(Services::StockFilter::All));
    stockFilterCombo_->addItem(QStringLiteral("متاح فقط"), static_cast<int>(Services::StockFilter::AvailableOnly));
    stockFilterCombo_->addItem(QStringLiteral("مخزون منخفض"), static_cast<int>(Services::StockFilter::LowStockOnly));
    stockFilterCombo_->addItem(QStringLiteral("نفد المخزون"), static_cast<int>(Services::StockFilter::OutOfStockOnly));

    sortCombo_ = new QComboBox(toolbarCard);
    sortCombo_->addItem(QStringLiteral("الترتيب الافتراضي"), static_cast<int>(Services::ProductSortOrder::DefaultIdAsc));
    sortCombo_->addItem(QStringLiteral("الأكثر مبيعاً (الشعبية)"), static_cast<int>(Services::ProductSortOrder::PopularityDesc));
    sortCombo_->addItem(QStringLiteral("السعر: من الأقل للأعلى"), static_cast<int>(Services::ProductSortOrder::PriceAsc));
    sortCombo_->addItem(QStringLiteral("السعر: من الأعلى للأقل"), static_cast<int>(Services::ProductSortOrder::PriceDesc));
    sortCombo_->addItem(QStringLiteral("الاسم: أ - ي"), static_cast<int>(Services::ProductSortOrder::NameAsc));
    sortCombo_->addItem(QStringLiteral("الاسم: ي - أ"), static_cast<int>(Services::ProductSortOrder::NameDesc));
    sortCombo_->addItem(QStringLiteral("المخزون: الأقل أولاً"), static_cast<int>(Services::ProductSortOrder::StockAsc));

    gridViewBtn_ = new QPushButton(toolbarCard);
    gridViewBtn_->setCheckable(true);
    gridViewBtn_->setChecked(true);
    gridViewBtn_->setProperty("chip", true);
    gridViewBtn_->setIcon(IconFactory::icon(AppIcon::Grid, Qt::white, 16));
    gridViewBtn_->setToolTip(QStringLiteral("عرض البطاقات"));
    gridViewBtn_->setCursor(Qt::PointingHandCursor);

    tableViewBtn_ = new QPushButton(toolbarCard);
    tableViewBtn_->setCheckable(true);
    tableViewBtn_->setProperty("chip", true);
    tableViewBtn_->setIcon(IconFactory::icon(AppIcon::List, Theme::color(Theme::DarkText), 16));
    tableViewBtn_->setToolTip(QStringLiteral("عرض الجدول التفصيلي"));
    tableViewBtn_->setCursor(Qt::PointingHandCursor);

    auto* addBtn = new QPushButton(QStringLiteral("إضافة منتج جديد"), toolbarCard);
    addBtn->setProperty("btnVariant", "primary");
    addBtn->setIcon(IconFactory::icon(AppIcon::Plus, Qt::white, 16));
    addBtn->setCursor(Qt::PointingHandCursor);

    toolLay->addWidget(searchEdit_, 2);
    toolLay->addWidget(categoryCombo_);
    toolLay->addWidget(stockFilterCombo_);
    toolLay->addWidget(sortCombo_);
    toolLay->addWidget(gridViewBtn_);
    toolLay->addWidget(tableViewBtn_);
    toolLay->addWidget(addBtn);
    root->addWidget(toolbarCard);

    countLabel_ = new QLabel(this);
    countLabel_->setProperty("muted", true);
    root->addWidget(countLabel_);

    viewStack_ = new QStackedWidget(this);

    // Page 0: Responsive Flow Card Grid
    auto* scroll = new QScrollArea(viewStack_);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    cardsContainer_ = new QWidget(scroll);
    cardsContainer_->setObjectName(QStringLiteral("scrollContents"));
    cardsContainer_->setAutoFillBackground(true);
    cardsFlow_ = new FlowLayout(cardsContainer_, 4, 16, 16);
    scroll->setWidget(cardsContainer_);
    viewStack_->addWidget(scroll);

    // Page 1: Detailed Table wrapped in white surface card
    auto* tableCard = new QFrame(viewStack_);
    tableCard->setProperty("card", true);
    auto* tableWrapLay = new QVBoxLayout(tableCard);
    tableWrapLay->setContentsMargins(14, 14, 14, 14);

    table_ = new QTableWidget(tableCard);
    table_->setColumnCount(9);
    table_->setHorizontalHeaderLabels({
        QStringLiteral("المعرف"),
        QStringLiteral("الصورة"),
        QStringLiteral("اسم المنتج"),
        QStringLiteral("التصنيف"),
        QStringLiteral("سعر البيع"),
        QStringLiteral("التكلفة"),
        QStringLiteral("المخزون"),
        QStringLiteral("الحالة"),
        QStringLiteral("إجراءات")
    });
    table_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    table_->setAlternatingRowColors(true);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->verticalHeader()->setDefaultSectionSize(62);
    table_->verticalHeader()->setVisible(false);
    tableWrapLay->addWidget(table_);
    viewStack_->addWidget(tableCard);

    root->addWidget(viewStack_, 1);

    connect(searchEdit_, &QLineEdit::textChanged, this, &ProductsPage::refresh);
    connect(categoryCombo_, &QComboBox::currentIndexChanged, this, &ProductsPage::refresh);
    connect(stockFilterCombo_, &QComboBox::currentIndexChanged, this, &ProductsPage::refresh);
    connect(sortCombo_, &QComboBox::currentIndexChanged, this, &ProductsPage::refresh);
    connect(addBtn, &QPushButton::clicked, this, &ProductsPage::openAddProductDialog);

    connect(gridViewBtn_, &QPushButton::clicked, this, [this]() {
        gridViewBtn_->setChecked(true);
        tableViewBtn_->setChecked(false);
        gridViewBtn_->setIcon(IconFactory::icon(AppIcon::Grid, Qt::white, 16));
        tableViewBtn_->setIcon(IconFactory::icon(AppIcon::List, Theme::color(Theme::DarkText), 16));
        viewStack_->setCurrentIndex(0);
    });
    connect(tableViewBtn_, &QPushButton::clicked, this, [this]() {
        tableViewBtn_->setChecked(true);
        gridViewBtn_->setChecked(false);
        gridViewBtn_->setIcon(IconFactory::icon(AppIcon::Grid, Theme::color(Theme::DarkText), 16));
        tableViewBtn_->setIcon(IconFactory::icon(AppIcon::List, Qt::white, 16));
        viewStack_->setCurrentIndex(1);
    });

    connect(&manager_, &Services::ShopManager::productsChanged, this, &ProductsPage::refresh);
    connect(&manager_, &Services::ShopManager::settingsChanged, this, &ProductsPage::refresh);
    connect(&manager_, &Services::ShopManager::dataReloaded, this, &ProductsPage::refresh);

    refresh();
}

void ProductsPage::filterBySearch(const QString& text) {
    searchEdit_->setText(text);
    searchEdit_->setFocus();
}

void ProductsPage::refreshCategoriesFilter() {
    const QString prev = categoryCombo_->currentData().toString();
    categoryCombo_->blockSignals(true);
    categoryCombo_->clear();
    categoryCombo_->addItem(QStringLiteral("كل التصنيفات"), QString());
    for (const QString& cat : manager_.categories()) {
        categoryCombo_->addItem(cat, cat);
    }
    const int idx = categoryCombo_->findData(prev);
    categoryCombo_->setCurrentIndex(idx >= 0 ? idx : 0);
    categoryCombo_->blockSignals(false);
}

void ProductsPage::refresh() {
    refreshCategoriesFilter();

    const QString search = searchEdit_->text();
    const QString cat = categoryCombo_->currentData().toString();
    const auto stockFilter = static_cast<Services::StockFilter>(stockFilterCombo_->currentData().toInt());
    const auto sortOrder = static_cast<Services::ProductSortOrder>(sortCombo_->currentData().toInt());

    const auto results = manager_.queryProducts(search, cat, stockFilter, sortOrder, false);
    countLabel_->setText(QStringLiteral("عرض %1 من أصل %2 منتج مسجل في الكتالوج")
                             .arg(results.size())
                             .arg(manager_.productsLinkedList().size()));

    populateGrid(results);
    populateTable(results);
}

void ProductsPage::populateGrid(const DS::DynamicArray<Models::Product>& products) {
    while (QLayoutItem* item = cardsFlow_->takeAt(0)) {
        if (QWidget* w = item->widget()) {
            w->deleteLater();
        }
        delete item;
    }

    if (products.isEmpty()) {
        auto* emptyLbl = new QLabel(QStringLiteral("لا توجد منتجات مطابقة لمعايير البحث أو التصفية."), cardsContainer_);
        emptyLbl->setStyleSheet(QStringLiteral("font-size: 14px; color: %1; padding: 32px;").arg(Theme::DarkSage));
        cardsFlow_->addWidget(emptyLbl);
        return;
    }

    const auto settings = manager_.settings();
    for (std::size_t i = 0; i < products.size(); ++i) {
        auto* card = new ProductCardWidget(
            products[i],
            ProductCardWidget::Mode::Management,
            manager_.appRoot(),
            settings.currency,
            settings.lowStockThreshold,
            cardsContainer_);

        connect(card, &ProductCardWidget::editRequested, this, &ProductsPage::openEditProductDialog);
        connect(card, &ProductCardWidget::deleteRequested, this, &ProductsPage::deleteProductById);
        connect(card, &ProductCardWidget::stockRequested, this, &ProductsPage::adjustStockById);

        cardsFlow_->addWidget(card);
    }
}

void ProductsPage::populateTable(const DS::DynamicArray<Models::Product>& products) {
    table_->setRowCount(0);
    const auto settings = manager_.settings();
    for (std::size_t i = 0; i < products.size(); ++i) {
        const auto& p = products[i];
        const int r = static_cast<int>(i);
        table_->insertRow(r);

        table_->setItem(r, 0, new QTableWidgetItem(QStringLiteral("#%1").arg(p.id)));

        auto* imgLbl = new QLabel(table_);
        imgLbl->setAlignment(Qt::AlignCenter);
        imgLbl->setPixmap(UiHelpers::loadProductPixmap(p.imagePath, manager_.appRoot(), 48, 48, 10));
        table_->setCellWidget(r, 1, imgLbl);

        table_->setItem(r, 2, new QTableWidgetItem(p.name));
        table_->setItem(r, 3, new QTableWidgetItem(p.category));

        auto* priceItem = new QTableWidgetItem(Utils::ArabicUtils::formatCurrency(p.price, settings.currency));
        priceItem->setForeground(Theme::color(Theme::DarkSage));
        QFont pf = priceItem->font();
        pf.setBold(true);
        priceItem->setFont(pf);
        table_->setItem(r, 4, priceItem);

        table_->setItem(r, 5, new QTableWidgetItem(
            p.costPrice.has_value() ? Utils::ArabicUtils::formatCurrency(*p.costPrice, settings.currency)
                                    : QStringLiteral("-")));

        auto* qtyItem = new QTableWidgetItem(QString::number(p.quantity));
        qtyItem->setTextAlignment(Qt::AlignCenter);
        table_->setItem(r, 6, qtyItem);

        QString statusText;
        QString badgeType;
        if (!p.available) {
            statusText = QStringLiteral("متوقف");
            badgeType = QStringLiteral("danger");
        } else if (p.isOutOfStock()) {
            statusText = QStringLiteral("نفد المخزون");
            badgeType = QStringLiteral("danger");
        } else if (p.isLowStock(settings.lowStockThreshold)) {
            statusText = QStringLiteral("مخزون منخفض");
            badgeType = QStringLiteral("warning");
        } else {
            statusText = QStringLiteral("متاح");
            badgeType = QStringLiteral("success");
        }

        auto* badgeWrap = new QWidget(table_);
        auto* badgeLay = new QHBoxLayout(badgeWrap);
        badgeLay->setContentsMargins(6, 4, 6, 4);
        auto* statusLbl = new QLabel(statusText, badgeWrap);
        statusLbl->setProperty("badge", badgeType);
        statusLbl->setAlignment(Qt::AlignCenter);
        statusLbl->setMinimumWidth(statusLbl->sizeHint().width() + 26);
        badgeLay->addWidget(statusLbl, 0, Qt::AlignCenter);
        badgeWrap->setMinimumWidth(statusLbl->minimumWidth() + 14);
        table_->setCellWidget(r, 7, badgeWrap);

        auto* actionsWrap = new QWidget(table_);
        auto* actLay = new QHBoxLayout(actionsWrap);
        actLay->setContentsMargins(4, 4, 4, 4);
        actLay->setSpacing(6);

        auto* editBtn = new QPushButton(QStringLiteral("تعديل"), actionsWrap);
        editBtn->setProperty("btnVariant", "softSage");
        editBtn->setProperty("compact", true);
        editBtn->setMinimumWidth(58);
        editBtn->setCursor(Qt::PointingHandCursor);
        connect(editBtn, &QPushButton::clicked, this, [this, id = p.id]() { openEditProductDialog(id); });

        auto* imgBtn = new QPushButton(actionsWrap);
        imgBtn->setProperty("iconOnly", true);
        imgBtn->setIcon(IconFactory::icon(AppIcon::Image, Theme::color(Theme::DarkText), 15));
        imgBtn->setToolTip(QStringLiteral("تغيير الصورة"));
        imgBtn->setCursor(Qt::PointingHandCursor);
        connect(imgBtn, &QPushButton::clicked, this, [this, id = p.id]() { changeImageById(id); });

        auto* stockBtn = new QPushButton(actionsWrap);
        stockBtn->setProperty("iconOnly", true);
        stockBtn->setIcon(IconFactory::icon(AppIcon::Inventory, Theme::color(Theme::Success), 15));
        stockBtn->setToolTip(QStringLiteral("تحديث المخزون"));
        stockBtn->setCursor(Qt::PointingHandCursor);
        connect(stockBtn, &QPushButton::clicked, this, [this, id = p.id]() { adjustStockById(id); });

        auto* delBtn = new QPushButton(actionsWrap);
        delBtn->setProperty("btnVariant", "danger");
        delBtn->setProperty("iconOnly", true);
        delBtn->setIcon(IconFactory::icon(AppIcon::Trash, Theme::color(Theme::Danger), 15));
        delBtn->setToolTip(QStringLiteral("حذف"));
        delBtn->setCursor(Qt::PointingHandCursor);
        connect(delBtn, &QPushButton::clicked, this, [this, id = p.id]() { deleteProductById(id); });

        actLay->addWidget(editBtn);
        actLay->addWidget(imgBtn);
        actLay->addWidget(stockBtn);
        actLay->addWidget(delBtn);
        actionsWrap->setMinimumWidth(180);
        table_->setCellWidget(r, 8, actionsWrap);
    }
    table_->resizeColumnsToContents();
    table_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    table_->horizontalHeader()->setSectionResizeMode(8, QHeaderView::Fixed);
    table_->setColumnWidth(8, 208);
}

void ProductsPage::openAddProductDialog() {
    ProductDialog dlg(manager_.appRoot(), manager_.categories(), nullptr, this);
    if (dlg.exec() == QDialog::Accepted) {
        QString err;
        const auto prod = dlg.product();
        if (!manager_.addProduct(prod, &err)) {
            UiHelpers::showErrorArabic(this, QStringLiteral("خطأ في الإضافة"), err);
        } else {
            UiHelpers::showToast(this, QStringLiteral("تمت إضافة المنتج «%1» بنجاح").arg(prod.name), ToastType::Success);
        }
    }
}

void ProductsPage::openEditProductDialog(int productId) {
    const auto prodOpt = manager_.findProductByIdBst(productId);
    if (!prodOpt.has_value()) {
        return;
    }
    ProductDialog dlg(manager_.appRoot(), manager_.categories(), &(*prodOpt), this);
    if (dlg.exec() == QDialog::Accepted) {
        QString err;
        const auto updated = dlg.product();
        if (!manager_.updateProduct(updated, &err)) {
            UiHelpers::showErrorArabic(this, QStringLiteral("خطأ في التعديل"), err);
        } else {
            UiHelpers::showToast(this, QStringLiteral("تم تحديث «%1» بنجاح").arg(updated.name), ToastType::Success);
        }
    }
}

void ProductsPage::deleteProductById(int productId) {
    const auto prodOpt = manager_.findProductByIdBst(productId);
    if (!prodOpt.has_value()) {
        return;
    }
    if (!UiHelpers::confirmArabic(
            this,
            QStringLiteral("تأكيد الحذف"),
            QStringLiteral("هل أنت متأكد من حذف المنتج «%1»؟\n(يمكنك التراجع لاحقاً من زر التراجع في الشريط العلوي)").arg(prodOpt->name))) {
        return;
    }
    QString err;
    if (!manager_.deleteProduct(productId, &err)) {
        UiHelpers::showErrorArabic(this, QStringLiteral("خطأ في الحذف"), err);
    } else {
        UiHelpers::showToast(this, QStringLiteral("تم حذف «%1» (يمكن التراجع من الشريط العلوي)").arg(prodOpt->name), ToastType::Warning);
    }
}

void ProductsPage::adjustStockById(int productId) {
    const auto prodOpt = manager_.findProductByIdBst(productId);
    if (!prodOpt.has_value()) {
        return;
    }
    StockAdjustDialog dlg(*prodOpt, this);
    if (dlg.exec() == QDialog::Accepted) {
        QString err;
        if (!manager_.adjustStock(productId, dlg.newQuantity(), dlg.movementType(), dlg.note(), &err)) {
            UiHelpers::showErrorArabic(this, QStringLiteral("خطأ في المخزون"), err);
        } else {
            UiHelpers::showToast(this, QStringLiteral("تم تحديث مخزون «%1»").arg(prodOpt->name), ToastType::Success);
        }
    }
}

void ProductsPage::changeImageById(int productId) {
    const auto prodOpt = manager_.findProductByIdBst(productId);
    if (!prodOpt.has_value()) {
        return;
    }
    const QString file = QFileDialog::getOpenFileName(
        this,
        QStringLiteral("اختر صورة جديدة للمنتج"),
        QString(),
        QStringLiteral("صور المنتجات (*.png *.jpg *.jpeg)"));
    if (file.isEmpty()) {
        return;
    }
    QString err;
    const QString managedRel = Utils::PathUtils::importManagedImage(file, manager_.appRoot(), &err);
    if (managedRel.isEmpty()) {
        UiHelpers::showErrorArabic(this, QStringLiteral("خطأ"), err);
        return;
    }
    Models::Product updated = *prodOpt;
    updated.imagePath = managedRel;
    if (!manager_.updateProduct(updated, &err)) {
        UiHelpers::showErrorArabic(this, QStringLiteral("خطأ"), err);
    } else {
        UiHelpers::showToast(this, QStringLiteral("تم تحديث صورة «%1» بنجاح").arg(updated.name), ToastType::Success);
    }
}

} // namespace FlowerShop::UI
