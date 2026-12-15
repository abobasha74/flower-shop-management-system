#include "ui/SalesHistoryPage.hpp"
#include "ui/IconFactory.hpp"
#include "ui/ReceiptDialog.hpp"
#include "ui/ThemePalette.hpp"
#include "utils/ArabicUtils.hpp"

#include <QDate>
#include <QFrame>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLocale>
#include <QVBoxLayout>

namespace FlowerShop::UI {

SalesHistoryPage::SalesHistoryPage(Services::ShopManager& manager, QWidget* parent)
    : QWidget(parent), manager_(manager) {
    setLayoutDirection(Qt::RightToLeft);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    root->setSpacing(14);

    // Summary KPI cards
    auto* kpiRow = new QHBoxLayout();
    kpiRow->setSpacing(14);
    countCard_ = new StatCardWidget(
        QStringLiteral("عدد الفواتير"),
        AppIcon::SalesHistory,
        Theme::color(Theme::DarkSage),
        Theme::color(Theme::SoftSage),
        this);
    revenueCard_ = new StatCardWidget(
        QStringLiteral("إجمالي المبيعات المعروضة"),
        AppIcon::Currency,
        Theme::color(Theme::Success),
        Theme::color(Theme::SoftSuccessBg),
        this);
    avgCard_ = new StatCardWidget(
        QStringLiteral("متوسط قيمة الفاتورة"),
        AppIcon::TrendUp,
        Theme::color(Theme::DarkBlushText),
        Theme::color(Theme::LightBlush),
        this);
    kpiRow->addWidget(countCard_);
    kpiRow->addWidget(revenueCard_);
    kpiRow->addWidget(avgCard_);
    root->addLayout(kpiRow);

    // Filters bar
    auto* filterCard = new QFrame(this);
    filterCard->setProperty("card", true);
    auto* fLay = new QHBoxLayout(filterCard);
    fLay->setContentsMargins(16, 12, 16, 12);
    fLay->setSpacing(10);

    searchEdit_ = new QLineEdit(filterCard);
    searchEdit_->setPlaceholderText(QStringLiteral("ابحث برقم الفاتورة (مثل INV-...) أو اسم العميل..."));
    searchEdit_->setClearButtonEnabled(true);
    searchEdit_->addAction(
        IconFactory::icon(AppIcon::Search, Theme::color(Theme::SecondaryText), 14),
        QLineEdit::LeadingPosition);

    filterDateCheck_ = new QCheckBox(QStringLiteral("تصفية بالتاريخ:"), filterCard);
    fromDateEdit_ = new QDateEdit(QDate::currentDate().addDays(-30), filterCard);
    fromDateEdit_->setLocale(QLocale::c());
    fromDateEdit_->setCalendarPopup(true);
    fromDateEdit_->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    fromDateEdit_->setEnabled(false);

    toDateEdit_ = new QDateEdit(QDate::currentDate(), filterCard);
    toDateEdit_->setLocale(QLocale::c());
    toDateEdit_->setCalendarPopup(true);
    toDateEdit_->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    toDateEdit_->setEnabled(false);

    auto* todayBtn = new QPushButton(QStringLiteral("اليوم"), filterCard);
    todayBtn->setProperty("btnVariant", "softSage");
    todayBtn->setCursor(Qt::PointingHandCursor);
    auto* allBtn = new QPushButton(QStringLiteral("الكل"), filterCard);
    allBtn->setCursor(Qt::PointingHandCursor);

    fLay->addWidget(searchEdit_, 2);
    fLay->addWidget(filterDateCheck_);
    fLay->addWidget(new QLabel(QStringLiteral("من:"), filterCard));
    fLay->addWidget(fromDateEdit_);
    fLay->addWidget(new QLabel(QStringLiteral("إلى:"), filterCard));
    fLay->addWidget(toDateEdit_);
    fLay->addWidget(todayBtn);
    fLay->addWidget(allBtn);
    root->addWidget(filterCard);

    auto* split = new QHBoxLayout();
    split->setSpacing(16);

    // Sales Table
    auto* tableCard = new QFrame(this);
    tableCard->setProperty("card", true);
    auto* tLay = new QVBoxLayout(tableCard);
    tLay->setContentsMargins(16, 16, 16, 16);
    tLay->setSpacing(10);

    auto* tableTitle = new QLabel(QStringLiteral("سجل المعاملات والفواتير"), tableCard);
    tableTitle->setProperty("sectionTitle", true);
    tLay->addWidget(tableTitle);

    salesTable_ = new QTableWidget(tableCard);
    salesTable_->setColumnCount(8);
    salesTable_->setHorizontalHeaderLabels({
        QStringLiteral("رقم الفاتورة"),
        QStringLiteral("التاريخ"),
        QStringLiteral("العميل"),
        QStringLiteral("الأصناف"),
        QStringLiteral("الدفع"),
        QStringLiteral("الحالة"),
        QStringLiteral("الخصم"),
        QStringLiteral("الإجمالي")
    });
    salesTable_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Interactive);
    salesTable_->setColumnWidth(2, 170);
    salesTable_->setAlternatingRowColors(true);
    salesTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
    salesTable_->setSelectionMode(QAbstractItemView::SingleSelection);
    salesTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    salesTable_->verticalHeader()->setVisible(false);
    salesTable_->verticalHeader()->setDefaultSectionSize(46);
    tLay->addWidget(salesTable_);
    split->addWidget(tableCard, 12);

    // Details panel
    auto* detailCard = new QFrame(this);
    detailCard->setProperty("card", true);
    detailCard->setMinimumWidth(330);
    auto* dLay = new QVBoxLayout(detailCard);
    dLay->setContentsMargins(16, 16, 16, 16);
    dLay->setSpacing(12);

    auto* headerBox = new QFrame(detailCard);
    headerBox->setProperty("ivoryCard", true);
    auto* hbLay = new QVBoxLayout(headerBox);
    hbLay->setContentsMargins(14, 12, 14, 12);
    hbLay->setSpacing(6);

    auto* titleRow = new QHBoxLayout();
    detailTitleLbl_ = new QLabel(QStringLiteral("تفاصيل الفاتورة"), headerBox);
    detailTitleLbl_->setProperty("sectionTitle", true);
    detailStatusLbl_ = new QLabel(QStringLiteral("مدفوع"), headerBox);
    detailStatusLbl_->setProperty("badge", "success");
    detailStatusLbl_->setVisible(false);
    titleRow->addWidget(detailTitleLbl_);
    titleRow->addStretch();
    titleRow->addWidget(detailStatusLbl_);

    detailMetaLbl_ = new QLabel(QStringLiteral("اختر فاتورة من السجل لعرض تفاصيلها."), headerBox);
    detailMetaLbl_->setProperty("muted", true);
    detailMetaLbl_->setWordWrap(true);

    hbLay->addLayout(titleRow);
    hbLay->addWidget(detailMetaLbl_);
    dLay->addWidget(headerBox);

    itemsTable_ = new QTableWidget(detailCard);
    itemsTable_->setColumnCount(4);
    itemsTable_->setHorizontalHeaderLabels({
        QStringLiteral("المنتج"),
        QStringLiteral("الكمية"),
        QStringLiteral("السعر"),
        QStringLiteral("الإجمالي")
    });
    itemsTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    itemsTable_->setAlternatingRowColors(true);
    itemsTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    itemsTable_->verticalHeader()->setVisible(false);
    itemsTable_->verticalHeader()->setDefaultSectionSize(40);

    receiptBtn_ = new QPushButton(QStringLiteral("عرض / طباعة الإيصال"), detailCard);
    receiptBtn_->setProperty("btnVariant", "primary");
    receiptBtn_->setMinimumHeight(42);
    receiptBtn_->setIcon(IconFactory::icon(AppIcon::Receipt, Qt::white, 16));
    receiptBtn_->setCursor(Qt::PointingHandCursor);
    receiptBtn_->setEnabled(false);

    dLay->addWidget(itemsTable_, 1);
    dLay->addWidget(receiptBtn_);
    split->addWidget(detailCard, 5);

    root->addLayout(split, 1);

    connect(searchEdit_, &QLineEdit::textChanged, this, &SalesHistoryPage::refresh);
    connect(filterDateCheck_, &QCheckBox::toggled, this, [this](bool on) {
        fromDateEdit_->setEnabled(on);
        toDateEdit_->setEnabled(on);
        refresh();
    });
    connect(fromDateEdit_, &QDateEdit::dateChanged, this, &SalesHistoryPage::refresh);
    connect(toDateEdit_, &QDateEdit::dateChanged, this, &SalesHistoryPage::refresh);
    connect(todayBtn, &QPushButton::clicked, this, [this]() {
        filterDateCheck_->setChecked(true);
        const QDate today = QDate::currentDate();
        fromDateEdit_->setDate(today);
        toDateEdit_->setDate(today);
        refresh();
    });
    connect(allBtn, &QPushButton::clicked, this, [this]() {
        filterDateCheck_->setChecked(false);
        searchEdit_->clear();
        refresh();
    });
    connect(salesTable_, &QTableWidget::itemSelectionChanged, this, &SalesHistoryPage::onSaleSelected);
    connect(receiptBtn_, &QPushButton::clicked, this, &SalesHistoryPage::onOpenSelectedReceipt);

    connect(&manager_, &Services::ShopManager::salesChanged, this, &SalesHistoryPage::refresh);
    connect(&manager_, &Services::ShopManager::settingsChanged, this, &SalesHistoryPage::refresh);
    connect(&manager_, &Services::ShopManager::dataReloaded, this, &SalesHistoryPage::refresh);

    refresh();
}

void SalesHistoryPage::refresh() {
    const QString fromIso = filterDateCheck_->isChecked() ? fromDateEdit_->date().toString(Qt::ISODate) : QString();
    const QString toIso = filterDateCheck_->isChecked() ? toDateEdit_->date().toString(Qt::ISODate) : QString();
    const QList<Models::Sale> sales = manager_.getSales(fromIso, toIso, searchEdit_->text());
    const QString currency = manager_.settings().currency;

    double totalRev = 0.0;
    for (const auto& s : sales) {
        totalRev += s.totalAmount;
    }
    const double avg = sales.isEmpty() ? 0.0 : (totalRev / sales.size());

    countCard_->setValue(QString::number(sales.size()), Theme::color(Theme::DarkSage));
    countCard_->setSubtitle(QStringLiteral("فاتورة مطابقة للتصفية"));
    revenueCard_->setValue(Utils::ArabicUtils::formatCompactCurrency(totalRev, currency), Theme::color(Theme::SuccessText));
    revenueCard_->setSubtitle(QStringLiteral("إجمالي التحصيل"));
    avgCard_->setValue(Utils::ArabicUtils::formatCompactCurrency(avg, currency), Theme::color(Theme::DarkText));
    avgCard_->setSubtitle(QStringLiteral("متوسط الفاتورة الواحدة"));

    salesTable_->blockSignals(true);
    salesTable_->setRowCount(0);
    for (int i = 0; i < sales.size(); ++i) {
        const auto& s = sales.at(i);
        salesTable_->insertRow(i);

        auto* rItem = new QTableWidgetItem(s.receiptNumber);
        rItem->setData(Qt::UserRole, s.id);
        QFont rf = rItem->font();
        rf.setBold(true);
        rItem->setFont(rf);
        salesTable_->setItem(i, 0, rItem);
        salesTable_->setItem(i, 1, new QTableWidgetItem(Utils::ArabicUtils::formatDisplayDate(s.createdAt)));
        salesTable_->setItem(i, 2, new QTableWidgetItem(s.customerName));

        auto* cntItem = new QTableWidgetItem(QString::number(s.items.size()));
        cntItem->setTextAlignment(Qt::AlignCenter);
        salesTable_->setItem(i, 3, cntItem);

        salesTable_->setItem(i, 4, new QTableWidgetItem(s.paymentMethod));

        auto* statusWrap = new QWidget(salesTable_);
        auto* sl = new QHBoxLayout(statusWrap);
        sl->setContentsMargins(6, 4, 6, 4);
        auto* sLbl = new QLabel(QStringLiteral("مدفوع"), statusWrap);
        sLbl->setProperty("badge", "success");
        sLbl->setAlignment(Qt::AlignCenter);
        sLbl->setMinimumWidth(sLbl->sizeHint().width() + 26);
        sl->addWidget(sLbl, 0, Qt::AlignCenter);
        statusWrap->setMinimumWidth(sLbl->minimumWidth() + 14);
        salesTable_->setCellWidget(i, 5, statusWrap);

        salesTable_->setItem(i, 6, new QTableWidgetItem(Utils::ArabicUtils::formatCompactCurrency(s.discount, currency)));
        auto* totItem = new QTableWidgetItem(Utils::ArabicUtils::formatCurrency(s.totalAmount, currency));
        totItem->setForeground(Theme::color(Theme::DarkSage));
        QFont tf = totItem->font();
        tf.setBold(true);
        totItem->setFont(tf);
        salesTable_->setItem(i, 7, totItem);
    }
    salesTable_->resizeColumnsToContents();
    salesTable_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Interactive);
    salesTable_->setColumnWidth(2, qMax(170, salesTable_->columnWidth(2)));
    salesTable_->horizontalHeader()->setStretchLastSection(true);
    salesTable_->blockSignals(false);

    if (sales.size() > 0) {
        salesTable_->selectRow(0);
        onSaleSelected();
    } else {
        selectedSaleId_ = 0;
        detailTitleLbl_->setText(QStringLiteral("تفاصيل الفاتورة"));
        detailStatusLbl_->setVisible(false);
        detailMetaLbl_->setText(QStringLiteral("لا توجد فواتير مطابقة للبحث الحالي."));
        itemsTable_->setRowCount(0);
        receiptBtn_->setEnabled(false);
    }
}

void SalesHistoryPage::onSaleSelected() {
    const int row = salesTable_->currentRow();
    if (row < 0) {
        return;
    }
    selectedSaleId_ = salesTable_->item(row, 0)->data(Qt::UserRole).toInt();
    const auto saleOpt = manager_.getSaleById(selectedSaleId_);
    if (!saleOpt.has_value()) {
        return;
    }
    const auto& s = *saleOpt;
    const QString currency = manager_.settings().currency;

    detailTitleLbl_->setText(QStringLiteral("فاتورة رقم ") + s.receiptNumber);
    detailStatusLbl_->setVisible(true);
    detailMetaLbl_->setText(
        QStringLiteral("العميل: %1\nالتاريخ: %2\nطريقة الدفع: %3  |  الإجمالي: %4")
            .arg(s.customerName)
            .arg(Utils::ArabicUtils::formatDisplayDateTime(s.createdAt))
            .arg(s.paymentMethod)
            .arg(Utils::ArabicUtils::formatCurrency(s.totalAmount, currency)));

    itemsTable_->setRowCount(0);
    for (int i = 0; i < s.items.size(); ++i) {
        const auto& it = s.items.at(i);
        itemsTable_->insertRow(i);
        itemsTable_->setItem(i, 0, new QTableWidgetItem(it.productName));
        auto* qItem = new QTableWidgetItem(QString::number(it.quantity));
        qItem->setTextAlignment(Qt::AlignCenter);
        itemsTable_->setItem(i, 1, qItem);
        itemsTable_->setItem(i, 2, new QTableWidgetItem(Utils::ArabicUtils::formatCompactCurrency(it.unitPrice, currency)));
        auto* totItem = new QTableWidgetItem(Utils::ArabicUtils::formatCompactCurrency(it.totalPrice, currency));
        totItem->setForeground(Theme::color(Theme::DarkSage));
        itemsTable_->setItem(i, 3, totItem);
    }
    itemsTable_->resizeColumnsToContents();
    itemsTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    receiptBtn_->setEnabled(true);
}

void SalesHistoryPage::onOpenSelectedReceipt() {
    if (selectedSaleId_ <= 0) {
        return;
    }
    const auto saleOpt = manager_.getSaleById(selectedSaleId_);
    if (saleOpt.has_value()) {
        ReceiptDialog dlg(*saleOpt, manager_.settings(), manager_.appRoot(), this);
        dlg.exec();
    }
}

} // namespace FlowerShop::UI
