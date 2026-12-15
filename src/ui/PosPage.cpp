#include "ui/PosPage.hpp"
#include "ui/CustomerDialog.hpp"
#include "ui/IconFactory.hpp"
#include "ui/PendingOrdersDialog.hpp"
#include "ui/ProductCardWidget.hpp"
#include "ui/ReceiptDialog.hpp"
#include "ui/ThemePalette.hpp"
#include "ui/UiHelpers.hpp"
#include "utils/ArabicUtils.hpp"

#include <QFrame>
#include <QGridLayout>
#include <QLocale>
#include <QScrollArea>
#include <algorithm>

namespace FlowerShop::UI {

PosPage::PosPage(Services::ShopManager& manager, QWidget* parent)
    : QWidget(parent), manager_(manager) {
    setLayoutDirection(Qt::RightToLeft);

    auto* mainSplit = new QHBoxLayout(this);
    mainSplit->setContentsMargins(24, 18, 24, 18);
    mainSplit->setSpacing(18);

    // ==================== Right (RTL Start): Catalog Panel ====================
    auto* catalogPane = new QVBoxLayout();
    catalogPane->setSpacing(12);

    auto* searchCard = new QFrame(this);
    searchCard->setProperty("card", true);
    auto* searchRow = new QHBoxLayout(searchCard);
    searchRow->setContentsMargins(14, 10, 14, 10);
    searchRow->setSpacing(10);

    searchEdit_ = new QLineEdit(searchCard);
    searchEdit_->setPlaceholderText(QStringLiteral("ابحث عن باقة بالاسم أو #الرقم لإضافتها سريعاً..."));
    searchEdit_->setClearButtonEnabled(true);
    searchEdit_->addAction(
        IconFactory::icon(AppIcon::Search, Theme::color(Theme::SecondaryText), 14),
        QLineEdit::LeadingPosition);

    sortCombo_ = new QComboBox(searchCard);
    sortCombo_->addItem(QStringLiteral("الأكثر مبيعاً"), static_cast<int>(Services::ProductSortOrder::PopularityDesc));
    sortCombo_->addItem(QStringLiteral("السعر: الأقل أولاً"), static_cast<int>(Services::ProductSortOrder::PriceAsc));
    sortCombo_->addItem(QStringLiteral("السعر: الأعلى أولاً"), static_cast<int>(Services::ProductSortOrder::PriceDesc));
    sortCombo_->addItem(QStringLiteral("الاسم: أ - ي"), static_cast<int>(Services::ProductSortOrder::NameAsc));

    searchRow->addWidget(searchEdit_, 1);
    searchRow->addWidget(sortCombo_);
    catalogPane->addWidget(searchCard);

    // Category filter chips using responsive FlowLayout (zero horizontal clipping)
    chipsHost_ = new QWidget(this);
    chipsHost_->setObjectName(QStringLiteral("chipsHost"));
    chipsHost_->setStyleSheet(QStringLiteral("#chipsHost { background: transparent; }"));
    categoryChipsLayout_ = new FlowLayout(chipsHost_, 0, 8, 6);
    categoryChipsLayout_->setSizeConstraint(QLayout::SetMinimumSize);
    chipsHost_->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);
    categoryGroup_ = new QButtonGroup(this);
    categoryGroup_->setExclusive(true);
    catalogPane->addWidget(chipsHost_);

    auto* catalogScroll = new QScrollArea(this);
    catalogScroll->setWidgetResizable(true);
    catalogScroll->setFrameShape(QFrame::NoFrame);
    catalogScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    catalogScroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    catalogContainer_ = new QWidget(catalogScroll);
    catalogContainer_->setObjectName(QStringLiteral("scrollContents"));
    catalogContainer_->setAutoFillBackground(true);
    catalogContainer_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    catalogFlow_ = new FlowLayout(catalogContainer_, 2, 14, 14);
    catalogScroll->setWidget(catalogContainer_);
    catalogPane->addWidget(catalogScroll, 1);

    mainSplit->addLayout(catalogPane, 7);

    // ==================== Left (RTL End): Cart & Checkout Panel ====================
    auto* cartCard = new QFrame(this);
    cartCard->setProperty("card", true);
    cartCard->setMinimumWidth(380);
    cartCard->setMaximumWidth(436);
    auto* cartLayout = new QVBoxLayout(cartCard);
    cartLayout->setContentsMargins(16, 16, 16, 16);
    cartLayout->setSpacing(10);

    // Cart Header + Badge
    auto* cartTop = new QHBoxLayout();
    cartTop->setSpacing(8);
    auto* cartIconLbl = new QLabel(cartCard);
    cartIconLbl->setFixedSize(32, 32);
    cartIconLbl->setAlignment(Qt::AlignCenter);
    cartIconLbl->setStyleSheet(QStringLiteral("background-color: %1; border-radius: 9px;").arg(Theme::SoftSage));
    cartIconLbl->setPixmap(IconFactory::pixmap(AppIcon::Cart, Theme::color(Theme::DarkSage), 16));

    auto* cartTitle = new QLabel(QStringLiteral("سلة المبيعات الحالية"), cartCard);
    cartTitle->setProperty("sectionTitle", true);
    itemsCountLbl_ = new QLabel(QStringLiteral("0 أصناف"), cartCard);
    itemsCountLbl_->setProperty("badge", "blush");
    cartTop->addWidget(cartIconLbl);
    cartTop->addWidget(cartTitle);
    cartTop->addStretch();
    cartTop->addWidget(itemsCountLbl_);
    cartLayout->addLayout(cartTop);

    queueInfoBtn_ = new QPushButton(cartCard);
    queueInfoBtn_->setProperty("btnVariant", "softBlush");
    queueInfoBtn_->setIcon(IconFactory::icon(AppIcon::Queue, Theme::color(Theme::DarkBlushText), 15));
    queueInfoBtn_->setCursor(Qt::PointingHandCursor);
    connect(queueInfoBtn_, &QPushButton::clicked, this, &PosPage::onOpenPendingQueue);
    cartLayout->addWidget(queueInfoBtn_);

    // Customer selection row
    auto* custRow = new QHBoxLayout();
    custRow->setSpacing(6);
    customerCombo_ = new QComboBox(cartCard);
    auto* quickCustBtn = new QPushButton(cartCard);
    quickCustBtn->setProperty("btnVariant", "softSage");
    quickCustBtn->setProperty("iconOnly", true);
    quickCustBtn->setIcon(IconFactory::icon(AppIcon::Plus, Theme::color(Theme::DarkSage), 16));
    quickCustBtn->setToolTip(QStringLiteral("إضافة عميل جديد سريعاً"));
    quickCustBtn->setCursor(Qt::PointingHandCursor);
    connect(quickCustBtn, &QPushButton::clicked, this, &PosPage::onQuickAddCustomer);
    custRow->addWidget(customerCombo_, 1);
    custRow->addWidget(quickCustBtn);
    cartLayout->addLayout(custRow);

    // Cart Items scrollable area
    auto* cartScroll = new QScrollArea(cartCard);
    cartScroll->setWidgetResizable(true);
    cartScroll->setFrameShape(QFrame::NoFrame);
    cartListHost_ = new QWidget(cartScroll);
    cartListHost_->setStyleSheet(QStringLiteral("background-color: %1; border-radius: 12px;").arg(Theme::SoftSurface));
    cartListLayout_ = new QVBoxLayout(cartListHost_);
    cartListLayout_->setContentsMargins(8, 8, 8, 8);
    cartListLayout_->setSpacing(8);
    cartListLayout_->addStretch();
    cartScroll->setWidget(cartListHost_);
    cartLayout->addWidget(cartScroll, 1);

    // Discount, payment, notes
    auto* optsFrame = new QFrame(cartCard);
    optsFrame->setProperty("softCard", true);
    auto* optsLay = new QVBoxLayout(optsFrame);
    optsLay->setContentsMargins(12, 10, 12, 10);
    optsLay->setSpacing(8);

    auto* optsGrid = new QGridLayout();
    optsGrid->setHorizontalSpacing(10);
    optsGrid->setVerticalSpacing(8);

    auto* discCap = new QLabel(QStringLiteral("الخصم (ج.م):"), optsFrame);
    discCap->setStyleSheet(QStringLiteral("font-weight: 600; font-size: 12px;"));
    discountSpin_ = new QDoubleSpinBox(optsFrame);
    discountSpin_->setLocale(QLocale::c());
    discountSpin_->setDecimals(2);
    discountSpin_->setRange(0.0, 99999.0);
    discountSpin_->setSingleStep(10.0);
    discountSpin_->setMinimumWidth(120);

    auto* payCap = new QLabel(QStringLiteral("طريقة الدفع:"), optsFrame);
    payCap->setStyleSheet(QStringLiteral("font-weight: 600; font-size: 12px;"));
    paymentCombo_ = new QComboBox(optsFrame);
    paymentCombo_->addItems({
        QStringLiteral("نقدي"),
        QStringLiteral("بطاقة بنكية"),
        QStringLiteral("إنستاباي"),
        QStringLiteral("تحويل بنكي")
    });

    optsGrid->addWidget(discCap, 0, 0);
    optsGrid->addWidget(discountSpin_, 0, 1);
    optsGrid->addWidget(payCap, 1, 0);
    optsGrid->addWidget(paymentCombo_, 1, 1);
    optsGrid->setColumnStretch(1, 1);
    optsLay->addLayout(optsGrid);

    notesEdit_ = new QLineEdit(optsFrame);
    notesEdit_->setPlaceholderText(QStringLiteral("ملاحظات إضافية أو عبارة كارت الإهداء..."));
    optsLay->addWidget(notesEdit_);
    cartLayout->addWidget(optsFrame);

    // Summary Totals Card
    auto* totalsFrame = new QFrame(cartCard);
    totalsFrame->setProperty("ivoryCard", true);
    auto* totGrid = new QGridLayout(totalsFrame);
    totGrid->setContentsMargins(14, 10, 14, 10);
    totGrid->setSpacing(6);

    subtotalLbl_ = new QLabel(QStringLiteral("0.00 ج.م"), totalsFrame);
    subtotalLbl_->setObjectName(QStringLiteral("posSubtotalValue"));
    subtotalLbl_->setStyleSheet(QStringLiteral("QLabel#posSubtotalValue { font-weight: 700; color: %1; border: none; background: transparent; }").arg(Theme::DarkText));
    discountLbl_ = new QLabel(QStringLiteral("0.00 ج.م"), totalsFrame);
    discountLbl_->setObjectName(QStringLiteral("posDiscountValue"));
    discountLbl_->setStyleSheet(QStringLiteral("QLabel#posDiscountValue { font-weight: 700; color: %1; border: none; background: transparent; }").arg(Theme::Danger));
    totalLbl_ = new QLabel(QStringLiteral("0.00 ج.م"), totalsFrame);
    totalLbl_->setObjectName(QStringLiteral("posTotalValue"));
    totalLbl_->setStyleSheet(QStringLiteral("QLabel#posTotalValue { font-size: 19px; font-weight: 800; color: %1; border: none; background: transparent; }").arg(Theme::DarkSage));

    auto* subCap = new QLabel(QStringLiteral("المجموع الفرعي:"), totalsFrame);
    subCap->setProperty("muted", true);
    auto* discSummaryCap = new QLabel(QStringLiteral("الخصم:"), totalsFrame);
    discSummaryCap->setProperty("muted", true);
    auto* finalCap = new QLabel(QStringLiteral("الإجمالي النهائي:"), totalsFrame);
    finalCap->setStyleSheet(QStringLiteral("QLabel { font-size: 15px; font-weight: 800; color: %1; border: none; background: transparent; }").arg(Theme::DarkText));

    totGrid->addWidget(subCap, 0, 0);
    totGrid->addWidget(subtotalLbl_, 0, 1, Qt::AlignLeft);
    totGrid->addWidget(discSummaryCap, 1, 0);
    totGrid->addWidget(discountLbl_, 1, 1, Qt::AlignLeft);
    totGrid->addWidget(finalCap, 2, 0);
    totGrid->addWidget(totalLbl_, 2, 1, Qt::AlignLeft);
    cartLayout->addWidget(totalsFrame);

    // Checkout Action Buttons
    confirmSaleBtn_ = new QPushButton(QStringLiteral("إتمام البيع وإصدار الفاتورة"), cartCard);
    confirmSaleBtn_->setProperty("btnVariant", "primary");
    confirmSaleBtn_->setMinimumHeight(46);
    confirmSaleBtn_->setIcon(IconFactory::icon(AppIcon::Receipt, Qt::white, 17));
    confirmSaleBtn_->setCursor(Qt::PointingHandCursor);
    connect(confirmSaleBtn_, &QPushButton::clicked, this, &PosPage::onConfirmSale);
    cartLayout->addWidget(confirmSaleBtn_);

    auto* subActions = new QHBoxLayout();
    holdOrderBtn_ = new QPushButton(QStringLiteral("تعليق الطلب (طابور)"), cartCard);
    holdOrderBtn_->setProperty("btnVariant", "darkSage");
    holdOrderBtn_->setIcon(IconFactory::icon(AppIcon::Queue, Qt::white, 15));
    holdOrderBtn_->setCursor(Qt::PointingHandCursor);
    connect(holdOrderBtn_, &QPushButton::clicked, this, &PosPage::onHoldCurrentOrder);

    auto* clearBtn = new QPushButton(QStringLiteral("إفراغ السلة"), cartCard);
    clearBtn->setProperty("btnVariant", "danger");
    clearBtn->setCursor(Qt::PointingHandCursor);
    connect(clearBtn, &QPushButton::clicked, this, &PosPage::onClearCart);

    subActions->addWidget(holdOrderBtn_, 1);
    subActions->addWidget(clearBtn);
    cartLayout->addLayout(subActions);

    mainSplit->addWidget(cartCard, 4);

    connect(searchEdit_, &QLineEdit::textChanged, this, &PosPage::refreshCatalog);
    connect(sortCombo_, &QComboBox::currentIndexChanged, this, &PosPage::refreshCatalog);
    connect(discountSpin_, &QDoubleSpinBox::valueChanged, this, &PosPage::recalculateTotals);

    connect(&manager_, &Services::ShopManager::productsChanged, this, &PosPage::refreshCatalog);
    connect(&manager_, &Services::ShopManager::customersChanged, this, &PosPage::refreshCustomers);
    connect(&manager_, &Services::ShopManager::pendingQueueChanged, this, &PosPage::refreshQueueBanner);
    connect(&manager_, &Services::ShopManager::settingsChanged, this, [this]() {
        refreshCatalog();
        recalculateTotals();
    });
    connect(&manager_, &Services::ShopManager::dataReloaded, this, [this]() {
        cartItems_.clear();
        refreshCustomers();
        refreshCatalog();
        refreshQueueBanner();
        rebuildCartUi();
    });

    refreshCustomers();
    refreshCatalog();
    refreshQueueBanner();
    rebuildCartUi();
}

void PosPage::rebuildCategoryChips() {
    while (QLayoutItem* item = categoryChipsLayout_->takeAt(0)) {
        if (QWidget* w = item->widget()) {
            categoryGroup_->removeButton(qobject_cast<QAbstractButton*>(w));
            w->deleteLater();
        }
        delete item;
    }

    auto addChip = [&](const QString& label, const QString& dataVal) {
        auto* btn = new QPushButton(label, chipsHost_);
        btn->setCheckable(true);
        btn->setProperty("chip", true);
        btn->setCursor(Qt::PointingHandCursor);
        if (selectedCategory_ == dataVal) {
            btn->setChecked(true);
        }
        categoryGroup_->addButton(btn);
        categoryChipsLayout_->addWidget(btn);
        connect(btn, &QPushButton::clicked, this, [this, dataVal]() {
            selectedCategory_ = dataVal;
            refreshCatalog();
        });
    };

    addChip(QStringLiteral("الكل"), QString());
    categoryChipsLayout_->invalidate();
    categoryChipsLayout_->activate();
    chipsHost_->adjustSize();
    for (const QString& cat : manager_.categories()) {
        addChip(cat, cat);
    }
}

void PosPage::refreshCatalog() {
    rebuildCategoryChips();

    while (QLayoutItem* item = catalogFlow_->takeAt(0)) {
        if (QWidget* w = item->widget()) {
            w->deleteLater();
        }
        delete item;
    }

    const auto sortOrder = static_cast<Services::ProductSortOrder>(sortCombo_->currentData().toInt());
    const auto products = manager_.queryProducts(
        searchEdit_->text(), selectedCategory_, Services::StockFilter::All, sortOrder, true);

    if (products.isEmpty()) {
        auto* emptyLbl = new QLabel(QStringLiteral("لا توجد منتجات متاحة مطابقة لبحثك."), catalogContainer_);
        emptyLbl->setStyleSheet(QStringLiteral("font-size: 14px; color: %1; padding: 30px;").arg(Theme::DarkSage));
        catalogFlow_->addWidget(emptyLbl);
        return;
    }

    const auto settings = manager_.settings();
    for (std::size_t i = 0; i < products.size(); ++i) {
        auto* card = new ProductCardWidget(
            products[i],
            ProductCardWidget::Mode::PosCatalog,
            manager_.appRoot(),
            settings.currency,
            settings.lowStockThreshold,
            catalogContainer_);
        connect(card, &ProductCardWidget::addToCartRequested, this, &PosPage::onAddProductToCart);
        catalogFlow_->addWidget(card);
    }

    // Clamp any existing cart items to latest stock limits
    for (std::size_t i = 0; i < cartItems_.size(); ++i) {
        const auto prodOpt = manager_.findProductByIdBst(cartItems_[i].productId);
        if (prodOpt.has_value()) {
            cartItems_[i].maxStock = prodOpt->quantity;
            cartItems_[i].unitPrice = prodOpt->price;
            cartItems_[i].productName = prodOpt->name;
            if (cartItems_[i].quantity > prodOpt->quantity && prodOpt->quantity > 0) {
                cartItems_[i].quantity = prodOpt->quantity;
            }
        }
    }
    rebuildCartUi();
}

void PosPage::refreshCustomers() {
    const int prevId = customerCombo_->currentData().toInt();
    customerCombo_->clear();
    customerCombo_->addItem(QStringLiteral("عميل نقدي (بدون تسجيل)"), 0);
    for (const auto& c : manager_.getCustomers()) {
        const QString display = c.phone.isEmpty() ? c.name : QStringLiteral("%1 (%2)").arg(c.name, c.phone);
        customerCombo_->addItem(display, c.id);
    }
    const int idx = customerCombo_->findData(prevId);
    customerCombo_->setCurrentIndex(idx >= 0 ? idx : 0);
}

void PosPage::refreshQueueBanner() {
    const int count = manager_.pendingOrdersCount();
    queueInfoBtn_->setText(
        count > 0
            ? QStringLiteral("طابور الطلبات المعلقة (%1) — اضغط للاستدعاء").arg(count)
            : QStringLiteral("طابور الطلبات المعلقة (0)"));
}

void PosPage::onAddProductToCart(int productId) {
    const auto prodOpt = manager_.findProductByIdBst(productId);
    if (!prodOpt.has_value() || !prodOpt->isEffectivelyAvailable()) {
        UiHelpers::showWarningArabic(this, QStringLiteral("غير متاح"), QStringLiteral("هذا المنتج غير متاح حالياً أو نفد من المخزون."));
        return;
    }

    for (std::size_t i = 0; i < cartItems_.size(); ++i) {
        if (cartItems_[i].productId == productId) {
            if (cartItems_[i].quantity + 1 > prodOpt->quantity) {
                UiHelpers::showWarningArabic(
                    this,
                    QStringLiteral("تجاوز المخزون"),
                    QStringLiteral("لا يمكن إضافة أكثر من الكمية المتاحة بالمخزون (%1).").arg(prodOpt->quantity));
                return;
            }
            cartItems_[i].quantity += 1;
            rebuildCartUi();
            return;
        }
    }

    Models::CartItem item;
    item.productId = prodOpt->id;
    item.productName = prodOpt->name;
    item.imagePath = prodOpt->imagePath;
    item.unitPrice = prodOpt->price;
    item.costPrice = prodOpt->costPrice;
    item.quantity = 1;
    item.maxStock = prodOpt->quantity;
    cartItems_.pushBack(item);
    rebuildCartUi();
    UiHelpers::showToast(this, QStringLiteral("تمت إضافة «%1» إلى السلة").arg(prodOpt->name), ToastType::Info);
}

void PosPage::rebuildCartUi() {
    while (QLayoutItem* item = cartListLayout_->takeAt(0)) {
        if (QWidget* w = item->widget()) {
            w->deleteLater();
        }
        delete item;
    }

    const QString currency = manager_.settings().currency;

    if (cartItems_.isEmpty()) {
        auto* emptyLbl = new QLabel(QStringLiteral("السلة فارغة\nاضغط على أي باقة من الكتالوج لإضافتها"), cartListHost_);
        emptyLbl->setAlignment(Qt::AlignCenter);
        emptyLbl->setStyleSheet(QStringLiteral("color: %1; font-size: 13px; padding: 38px 12px;").arg(Theme::DarkSage));
        cartListLayout_->addWidget(emptyLbl);
    } else {
        for (std::size_t i = 0; i < cartItems_.size(); ++i) {
            const auto& ci = cartItems_[i];
            auto* rowCard = new QFrame(cartListHost_);
            rowCard->setStyleSheet(QStringLiteral(
                "QFrame { background-color: %1; border: 1px solid %2; border-radius: 12px; }")
                .arg(Theme::PureWhite, Theme::Borders));
            auto* rowLay = new QHBoxLayout(rowCard);
            rowLay->setContentsMargins(10, 8, 10, 8);
            rowLay->setSpacing(8);

            auto* thumb = new QLabel(rowCard);
            thumb->setFixedSize(44, 44);
            thumb->setPixmap(UiHelpers::loadProductPixmap(ci.imagePath, manager_.appRoot(), 44, 44, 9));
            rowLay->addWidget(thumb);

            auto* infoCol = new QVBoxLayout();
            infoCol->setSpacing(2);
            auto* nameLbl = new QLabel(ci.productName, rowCard);
            nameLbl->setStyleSheet(QStringLiteral("font-weight: 700; font-size: 12px; color: %1; border: none;").arg(Theme::DarkText));
            auto* unitLbl = new QLabel(
                QStringLiteral("%1 × %2 = %3")
                    .arg(Utils::ArabicUtils::formatCompactCurrency(ci.unitPrice, currency))
                    .arg(ci.quantity)
                    .arg(Utils::ArabicUtils::formatCompactCurrency(ci.lineTotal(), currency)),
                rowCard);
            unitLbl->setStyleSheet(QStringLiteral("font-size: 11px; color: %1; font-weight: 700; border: none;").arg(Theme::DarkSage));
            infoCol->addWidget(nameLbl);
            infoCol->addWidget(unitLbl);
            rowLay->addLayout(infoCol, 1);

            // Stepper controls: [-] [qty] [+]
            auto* minusBtn = new QPushButton(QStringLiteral("-"), rowCard);
            minusBtn->setProperty("stepperBtn", true);
            minusBtn->setEnabled(ci.quantity > 1);
            minusBtn->setCursor(Qt::PointingHandCursor);
            connect(minusBtn, &QPushButton::clicked, this, [this, idx = i]() {
                if (idx < cartItems_.size() && cartItems_[idx].quantity > 1) {
                    cartItems_[idx].quantity -= 1;
                    rebuildCartUi();
                }
            });

            auto* qtyLbl = new QLabel(QString::number(ci.quantity), rowCard);
            qtyLbl->setAlignment(Qt::AlignCenter);
            qtyLbl->setMinimumWidth(22);
            qtyLbl->setStyleSheet(QStringLiteral("font-weight: 800; font-size: 13px; color: %1; border: none;").arg(Theme::DarkText));

            auto* plusBtn = new QPushButton(QStringLiteral("+"), rowCard);
            plusBtn->setProperty("stepperBtn", true);
            plusBtn->setEnabled(ci.quantity < ci.maxStock);
            plusBtn->setCursor(Qt::PointingHandCursor);
            connect(plusBtn, &QPushButton::clicked, this, [this, idx = i]() {
                if (idx < cartItems_.size()) {
                    if (cartItems_[idx].quantity + 1 > cartItems_[idx].maxStock) {
                        UiHelpers::showWarningArabic(
                            this,
                            QStringLiteral("تجاوز المخزون"),
                            QStringLiteral("الحد الأقصى المتاح بالمخزون هو %1.").arg(cartItems_[idx].maxStock));
                        return;
                    }
                    cartItems_[idx].quantity += 1;
                    rebuildCartUi();
                }
            });

            auto* removeBtn = new QPushButton(rowCard);
            removeBtn->setProperty("btnVariant", "danger");
            removeBtn->setProperty("iconOnly", true);
            removeBtn->setIcon(IconFactory::icon(AppIcon::Trash, Theme::color(Theme::Danger), 14));
            removeBtn->setToolTip(QStringLiteral("حذف من السلة"));
            removeBtn->setCursor(Qt::PointingHandCursor);
            connect(removeBtn, &QPushButton::clicked, this, [this, idx = i]() {
                if (idx < cartItems_.size()) {
                    DS::DynamicArray<Models::CartItem> next;
                    for (std::size_t j = 0; j < cartItems_.size(); ++j) {
                        if (j != idx) {
                            next.pushBack(cartItems_[j]);
                        }
                    }
                    cartItems_ = std::move(next);
                    rebuildCartUi();
                }
            });

            rowLay->addWidget(plusBtn);
            rowLay->addWidget(qtyLbl);
            rowLay->addWidget(minusBtn);
            rowLay->addWidget(removeBtn);
            cartListLayout_->addWidget(rowCard);
        }
    }

    cartListLayout_->addStretch();
    recalculateTotals();
}

void PosPage::recalculateTotals() {
    const QString currency = manager_.settings().currency;
    double sub = 0.0;
    int totalUnits = 0;
    for (std::size_t i = 0; i < cartItems_.size(); ++i) {
        sub += cartItems_[i].lineTotal();
        totalUnits += cartItems_[i].quantity;
    }

    const double disc = std::min(discountSpin_->value(), sub);
    const double finalTot = std::max(0.0, sub - disc);

    itemsCountLbl_->setText(QStringLiteral("%1 صنف (%2 قطعة)").arg(cartItems_.size()).arg(totalUnits));
    subtotalLbl_->setText(Utils::ArabicUtils::formatCurrency(sub, currency));
    discountLbl_->setText(Utils::ArabicUtils::formatCurrency(disc, currency));
    totalLbl_->setText(Utils::ArabicUtils::formatCurrency(finalTot, currency));

    const bool hasItems = !cartItems_.isEmpty();
    confirmSaleBtn_->setEnabled(hasItems);
    holdOrderBtn_->setEnabled(hasItems);
}

void PosPage::onQuickAddCustomer() {
    CustomerDialog dlg(nullptr, this);
    if (dlg.exec() == QDialog::Accepted) {
        QString err;
        const auto saved = manager_.addCustomer(dlg.customer(), &err);
        if (!saved.has_value()) {
            UiHelpers::showErrorArabic(this, QStringLiteral("خطأ"), err);
            return;
        }
        refreshCustomers();
        const int idx = customerCombo_->findData(saved->id);
        if (idx >= 0) {
            customerCombo_->setCurrentIndex(idx);
        }
        UiHelpers::showToast(this, QStringLiteral("تم تسجيل العميل «%1»").arg(saved->name), ToastType::Success);
    }
}

void PosPage::onHoldCurrentOrder() {
    if (cartItems_.isEmpty()) {
        return;
    }
    Models::PendingOrder po;
    po.customerId = customerCombo_->currentData().toInt();
    po.customerName = po.customerId > 0
                          ? customerCombo_->currentText()
                          : QStringLiteral("عميل نقدي");
    po.discount = discountSpin_->value();
    po.paymentMethod = paymentCombo_->currentText();
    po.notes = notesEdit_->text().trimmed();
    po.items = cartItems_;

    QString err;
    const int ticket = manager_.enqueuePendingOrder(po, &err);
    cartItems_.clear();
    discountSpin_->setValue(0.0);
    notesEdit_->clear();
    customerCombo_->setCurrentIndex(0);
    rebuildCartUi();

    UiHelpers::showToast(this, QStringLiteral("تم تعليق الطلب برقم تذكرة T-%1").arg(ticket), ToastType::Info);
}

void PosPage::onOpenPendingQueue() {
    PendingOrdersDialog dlg(manager_, this);
    if (dlg.exec() == QDialog::Accepted && dlg.dequeuedOrder().has_value()) {
        loadPendingOrderIntoCart(*dlg.dequeuedOrder());
    }
}

void PosPage::loadPendingOrderIntoCart(const Models::PendingOrder& order) {
    if (!cartItems_.isEmpty()) {
        if (!UiHelpers::confirmArabic(
                this,
                QStringLiteral("استبدال السلة الحالية"),
                QStringLiteral("السلة الحالية تحتوي على منتجات. هل تريد استبدالها بالطلب المعلق T-%1؟").arg(order.ticketId))) {
            return;
        }
    }

    cartItems_.clear();
    for (std::size_t i = 0; i < order.items.size(); ++i) {
        Models::CartItem ci = order.items[i];
        const auto prodOpt = manager_.findProductByIdBst(ci.productId);
        if (prodOpt.has_value() && prodOpt->isEffectivelyAvailable()) {
            ci.maxStock = prodOpt->quantity;
            ci.unitPrice = prodOpt->price;
            ci.quantity = std::min(ci.quantity, prodOpt->quantity);
            cartItems_.pushBack(ci);
        }
    }

    const int custIdx = customerCombo_->findData(order.customerId);
    customerCombo_->setCurrentIndex(custIdx >= 0 ? custIdx : 0);
    discountSpin_->setValue(order.discount);
    const int payIdx = paymentCombo_->findText(order.paymentMethod);
    if (payIdx >= 0) {
        paymentCombo_->setCurrentIndex(payIdx);
    }
    notesEdit_->setText(order.notes);
    rebuildCartUi();
}

void PosPage::onClearCart() {
    if (cartItems_.isEmpty()) {
        return;
    }
    if (!UiHelpers::confirmArabic(this, QStringLiteral("إفراغ السلة"), QStringLiteral("هل تريد مسح جميع المنتجات من الفاتورة الحالية؟"))) {
        return;
    }
    cartItems_.clear();
    discountSpin_->setValue(0.0);
    notesEdit_->clear();
    rebuildCartUi();
}

void PosPage::onConfirmSale() {
    if (cartItems_.isEmpty()) {
        UiHelpers::showWarningArabic(this, QStringLiteral("سلة فارغة"), QStringLiteral("يرجى إضافة منتج واحد على الأقل لإتمام البيع."));
        return;
    }

    Models::Sale draft;
    draft.customerId = customerCombo_->currentData().toInt();
    if (draft.customerId > 0) {
        QString label = customerCombo_->currentText();
        const int parenIdx = label.indexOf(QStringLiteral(" ("));
        draft.customerName = (parenIdx > 0) ? label.left(parenIdx) : label;
    } else {
        draft.customerName = QStringLiteral("عميل نقدي");
    }
    draft.discount = discountSpin_->value();
    draft.paymentMethod = paymentCombo_->currentText();
    draft.notes = notesEdit_->text().trimmed();

    for (std::size_t i = 0; i < cartItems_.size(); ++i) {
        const auto& ci = cartItems_[i];
        Models::SaleItem si;
        si.productId = ci.productId;
        si.productName = ci.productName;
        si.quantity = ci.quantity;
        si.unitPrice = ci.unitPrice;
        si.unitCost = ci.costPrice;
        si.totalPrice = ci.lineTotal();
        draft.items.append(si);
    }

    QString err;
    const auto savedSale = manager_.completeSale(draft, &err);
    if (!savedSale.has_value()) {
        UiHelpers::showErrorArabic(this, QStringLiteral("تعذر إتمام البيع"), err);
        return;
    }

    cartItems_.clear();
    discountSpin_->setValue(0.0);
    notesEdit_->clear();
    customerCombo_->setCurrentIndex(0);
    rebuildCartUi();

    UiHelpers::showToast(this, QStringLiteral("تم إتمام البيع وإصدار الفاتورة %1").arg(savedSale->receiptNumber), ToastType::Success);
    ReceiptDialog receiptDlg(*savedSale, manager_.settings(), manager_.appRoot(), this);
    receiptDlg.exec();
}

} // namespace FlowerShop::UI
