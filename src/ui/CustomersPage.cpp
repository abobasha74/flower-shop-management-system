#include "ui/CustomersPage.hpp"
#include "ui/CustomerDialog.hpp"
#include "ui/IconFactory.hpp"
#include "ui/ReceiptDialog.hpp"
#include "ui/ThemePalette.hpp"
#include "ui/UiHelpers.hpp"
#include "utils/ArabicUtils.hpp"

#include <QFrame>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QPushButton>
#include <QVBoxLayout>

namespace FlowerShop::UI {

CustomersPage::CustomersPage(Services::ShopManager& manager, QWidget* parent)
    : QWidget(parent), manager_(manager) {
    setLayoutDirection(Qt::RightToLeft);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    root->setSpacing(14);

    // Top KPI Row
    auto* kpiRow = new QHBoxLayout();
    kpiRow->setSpacing(14);
    totalCustCard_ = new StatCardWidget(
        QStringLiteral("العملاء المسجلون"),
        AppIcon::Customers,
        Theme::color(Theme::DarkSage),
        Theme::color(Theme::SoftSage),
        this);
    totalOrdersCard_ = new StatCardWidget(
        QStringLiteral("طلبات العملاء المسجلين"),
        AppIcon::Receipt,
        Theme::color(Theme::DarkBlushText),
        Theme::color(Theme::LightBlush),
        this);
    totalSpentCard_ = new StatCardWidget(
        QStringLiteral("إجمالي مشتريات العملاء"),
        AppIcon::Currency,
        Theme::color(Theme::Success),
        Theme::color(Theme::SoftSuccessBg),
        this);
    kpiRow->addWidget(totalCustCard_);
    kpiRow->addWidget(totalOrdersCard_);
    kpiRow->addWidget(totalSpentCard_);
    root->addLayout(kpiRow);

    // Search & Add Toolbar
    auto* topCard = new QFrame(this);
    topCard->setProperty("card", true);
    auto* topLay = new QHBoxLayout(topCard);
    topLay->setContentsMargins(16, 12, 16, 12);
    topLay->setSpacing(10);

    searchEdit_ = new QLineEdit(topCard);
    searchEdit_->setPlaceholderText(QStringLiteral("ابحث باسم العميل أو رقم الهاتف أو العنوان..."));
    searchEdit_->setClearButtonEnabled(true);
    searchEdit_->addAction(
        IconFactory::icon(AppIcon::Search, Theme::color(Theme::SecondaryText), 14),
        QLineEdit::LeadingPosition);

    auto* addBtn = new QPushButton(QStringLiteral("إضافة عميل جديد"), topCard);
    addBtn->setProperty("btnVariant", "primary");
    addBtn->setIcon(IconFactory::icon(AppIcon::Plus, Qt::white, 16));
    addBtn->setCursor(Qt::PointingHandCursor);

    topLay->addWidget(searchEdit_, 1);
    topLay->addWidget(addBtn);
    root->addWidget(topCard);

    auto* split = new QHBoxLayout();
    split->setSpacing(16);

    // Customers table
    auto* listCard = new QFrame(this);
    listCard->setProperty("card", true);
    auto* listLay = new QVBoxLayout(listCard);
    listLay->setContentsMargins(16, 16, 16, 16);
    listLay->setSpacing(10);

    auto* listTitle = new QLabel(QStringLiteral("دليل العملاء"), listCard);
    listTitle->setProperty("sectionTitle", true);
    listLay->addWidget(listTitle);

    customersTable_ = new QTableWidget(listCard);
    customersTable_->setColumnCount(7);
    customersTable_->setHorizontalHeaderLabels({
        QStringLiteral("الاسم"),
        QStringLiteral("الهاتف"),
        QStringLiteral("العنوان"),
        QStringLiteral("الطلبات"),
        QStringLiteral("إجمالي المشتريات"),
        QStringLiteral("ملاحظات"),
        QStringLiteral("إجراءات")
    });
    customersTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    customersTable_->setAlternatingRowColors(true);
    customersTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
    customersTable_->setSelectionMode(QAbstractItemView::SingleSelection);
    customersTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    customersTable_->verticalHeader()->setVisible(false);
    customersTable_->verticalHeader()->setDefaultSectionSize(50);
    listLay->addWidget(customersTable_, 1);
    split->addWidget(listCard, 11);

    // Purchase history side card
    auto* histCard = new QFrame(this);
    histCard->setProperty("card", true);
    histCard->setMinimumWidth(370);
    auto* histLay = new QVBoxLayout(histCard);
    histLay->setContentsMargins(16, 16, 16, 16);
    histLay->setSpacing(10);

    auto* profileBox = new QFrame(histCard);
    profileBox->setProperty("ivoryCard", true);
    auto* profLay = new QVBoxLayout(profileBox);
    profLay->setContentsMargins(14, 12, 14, 12);
    profLay->setSpacing(4);

    detailsTitleLbl_ = new QLabel(QStringLiteral("سجل مشتريات العميل"), profileBox);
    detailsTitleLbl_->setProperty("sectionTitle", true);
    detailsMetaLbl_ = new QLabel(QStringLiteral("اختر عميلاً من القائمة لعرض فواتيره ومشترياته."), profileBox);
    detailsMetaLbl_->setProperty("muted", true);
    detailsMetaLbl_->setWordWrap(true);
    profLay->addWidget(detailsTitleLbl_);
    profLay->addWidget(detailsMetaLbl_);
    histLay->addWidget(profileBox);

    historyTable_ = new QTableWidget(histCard);
    historyTable_->setColumnCount(4);
    historyTable_->setHorizontalHeaderLabels({
        QStringLiteral("رقم الفاتورة"),
        QStringLiteral("التاريخ"),
        QStringLiteral("الإجمالي"),
        QStringLiteral("عرض")
    });
    historyTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    historyTable_->setAlternatingRowColors(true);
    historyTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    historyTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
    historyTable_->verticalHeader()->setVisible(false);
    historyTable_->verticalHeader()->setDefaultSectionSize(42);

    histLay->addWidget(historyTable_, 1);
    split->addWidget(histCard, 6);

    root->addLayout(split, 1);

    connect(searchEdit_, &QLineEdit::textChanged, this, &CustomersPage::refresh);
    connect(addBtn, &QPushButton::clicked, this, &CustomersPage::openAddCustomerDialog);
    connect(customersTable_, &QTableWidget::itemSelectionChanged, this, &CustomersPage::onCustomerSelected);
    connect(&manager_, &Services::ShopManager::customersChanged, this, &CustomersPage::refresh);
    connect(&manager_, &Services::ShopManager::salesChanged, this, &CustomersPage::refresh);
    connect(&manager_, &Services::ShopManager::dataReloaded, this, &CustomersPage::refresh);

    refresh();
}

void CustomersPage::refresh() {
    const auto customers = manager_.getCustomers(searchEdit_->text());
    const QString currency = manager_.settings().currency;

    int sumOrders = 0;
    double sumSpent = 0.0;
    for (const auto& c : customers) {
        sumOrders += c.totalOrders;
        sumSpent += c.totalSpent;
    }
    totalCustCard_->setValue(QString::number(customers.size()), Theme::color(Theme::DarkSage));
    totalCustCard_->setSubtitle(QStringLiteral("عملاء مطابقون للعرض الحالي"));
    totalOrdersCard_->setValue(QString::number(sumOrders), Theme::color(Theme::DarkText));
    totalOrdersCard_->setSubtitle(QStringLiteral("إجمالي الفواتير المسجلة"));
    totalSpentCard_->setValue(Utils::ArabicUtils::formatCompactCurrency(sumSpent, currency), Theme::color(Theme::SuccessText));
    totalSpentCard_->setSubtitle(QStringLiteral("إجمالي قيمة المشتريات"));

    customersTable_->blockSignals(true);
    customersTable_->setRowCount(0);
    int rowToSelect = -1;

    for (int i = 0; i < customers.size(); ++i) {
        const auto& c = customers.at(i);
        customersTable_->insertRow(i);

        auto* nameItem = new QTableWidgetItem(c.name);
        nameItem->setData(Qt::UserRole, c.id);
        QFont nf = nameItem->font();
        nf.setBold(true);
        nameItem->setFont(nf);
        customersTable_->setItem(i, 0, nameItem);
        customersTable_->setItem(i, 1, new QTableWidgetItem(c.phone));
        customersTable_->setItem(i, 2, new QTableWidgetItem(c.address));

        auto* ordItem = new QTableWidgetItem(QString::number(c.totalOrders));
        ordItem->setTextAlignment(Qt::AlignCenter);
        customersTable_->setItem(i, 3, ordItem);

        auto* spentItem = new QTableWidgetItem(Utils::ArabicUtils::formatCompactCurrency(c.totalSpent, currency));
        spentItem->setForeground(Theme::color(Theme::DarkSage));
        QFont sf = spentItem->font();
        sf.setBold(true);
        spentItem->setFont(sf);
        customersTable_->setItem(i, 4, spentItem);

        customersTable_->setItem(i, 5, new QTableWidgetItem(c.notes));

        auto* actWrap = new QWidget(customersTable_);
        auto* actLay = new QHBoxLayout(actWrap);
        actLay->setContentsMargins(4, 4, 4, 4);
        actLay->setSpacing(6);

        auto* editBtn = new QPushButton(QStringLiteral("تعديل"), actWrap);
        editBtn->setProperty("btnVariant", "softSage");
        editBtn->setProperty("compact", true);
        editBtn->setMinimumWidth(56);
        editBtn->setCursor(Qt::PointingHandCursor);
        connect(editBtn, &QPushButton::clicked, this, [this, id = c.id]() { editCustomerById(id); });

        auto* delBtn = new QPushButton(actWrap);
        delBtn->setProperty("btnVariant", "danger");
        delBtn->setProperty("iconOnly", true);
        delBtn->setIcon(IconFactory::icon(AppIcon::Trash, Theme::color(Theme::Danger), 14));
        delBtn->setCursor(Qt::PointingHandCursor);
        connect(delBtn, &QPushButton::clicked, this, [this, id = c.id]() { deleteCustomerById(id); });

        actLay->addWidget(editBtn);
        actLay->addWidget(delBtn);
        actWrap->setMinimumWidth(104);
        customersTable_->setCellWidget(i, 6, actWrap);

        if (c.id == selectedCustomerId_) {
            rowToSelect = i;
        }
    }

    customersTable_->resizeColumnsToContents();
    customersTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    customersTable_->horizontalHeader()->setSectionResizeMode(5, QHeaderView::Stretch);
    customersTable_->horizontalHeader()->setSectionResizeMode(6, QHeaderView::Fixed);
    customersTable_->setColumnWidth(6, 132);
    customersTable_->blockSignals(false);

    if (rowToSelect >= 0) {
        customersTable_->selectRow(rowToSelect);
    } else if (customers.size() > 0) {
        customersTable_->selectRow(0);
    } else {
        selectedCustomerId_ = 0;
        detailsTitleLbl_->setText(QStringLiteral("سجل مشتريات العميل"));
        detailsMetaLbl_->setText(QStringLiteral("لا يوجد عملاء لعرض بياناتهم."));
        historyTable_->setRowCount(0);
    }
}

void CustomersPage::onCustomerSelected() {
    const int row = customersTable_->currentRow();
    if (row < 0) {
        return;
    }
    const int cid = customersTable_->item(row, 0)->data(Qt::UserRole).toInt();
    const QString cname = customersTable_->item(row, 0)->text();
    selectedCustomerId_ = cid;
    loadPurchaseHistoryFor(cid, cname);
}

void CustomersPage::loadPurchaseHistoryFor(int customerId, const QString& customerName) {
    detailsTitleLbl_->setText(QStringLiteral("مشتريات: ") + customerName);
    const QList<Models::Sale> sales = manager_.getSales(QString(), QString(), QString(), customerId);
    const QString currency = manager_.settings().currency;

    double sum = 0.0;
    for (const auto& s : sales) {
        sum += s.totalAmount;
    }
    detailsMetaLbl_->setText(
        QStringLiteral("عدد الفواتير: %1  |  إجمالي الإنفاق: %2")
            .arg(sales.size())
            .arg(Utils::ArabicUtils::formatCurrency(sum, currency)));

    historyTable_->setRowCount(0);
    for (int i = 0; i < sales.size(); ++i) {
        const auto& s = sales.at(i);
        historyTable_->insertRow(i);
        historyTable_->setItem(i, 0, new QTableWidgetItem(s.receiptNumber));
        historyTable_->setItem(i, 1, new QTableWidgetItem(Utils::ArabicUtils::formatDisplayDate(s.createdAt)));
        auto* amtItem = new QTableWidgetItem(Utils::ArabicUtils::formatCompactCurrency(s.totalAmount, currency));
        amtItem->setForeground(Theme::color(Theme::DarkSage));
        historyTable_->setItem(i, 2, amtItem);

        auto* wrap = new QWidget(historyTable_);
        auto* wl = new QHBoxLayout(wrap);
        wl->setContentsMargins(3, 3, 3, 3);
        auto* viewBtn = new QPushButton(QStringLiteral("عرض"), wrap);
        viewBtn->setProperty("btnVariant", "softSage");
        viewBtn->setProperty("compact", true);
        viewBtn->setMinimumWidth(50);
        viewBtn->setCursor(Qt::PointingHandCursor);
        connect(viewBtn, &QPushButton::clicked, this, [this, sid = s.id]() {
            const auto opt = manager_.getSaleById(sid);
            if (opt.has_value()) {
                ReceiptDialog dlg(*opt, manager_.settings(), manager_.appRoot(), this);
                dlg.exec();
            }
        });
        wl->addWidget(viewBtn);
        wrap->setMinimumWidth(62);
        historyTable_->setCellWidget(i, 3, wrap);
    }
    historyTable_->resizeColumnsToContents();
    historyTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    historyTable_->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Fixed);
    historyTable_->setColumnWidth(3, 86);
}

void CustomersPage::openAddCustomerDialog() {
    CustomerDialog dlg(nullptr, this);
    if (dlg.exec() == QDialog::Accepted) {
        QString err;
        const auto saved = manager_.addCustomer(dlg.customer(), &err);
        if (!saved.has_value()) {
            UiHelpers::showErrorArabic(this, QStringLiteral("خطأ"), err);
        } else {
            selectedCustomerId_ = saved->id;
            refresh();
            UiHelpers::showToast(this, QStringLiteral("تمت إضافة العميل «%1» بنجاح").arg(saved->name), ToastType::Success);
        }
    }
}

void CustomersPage::editCustomerById(int customerId) {
    const auto all = manager_.getCustomers();
    for (const auto& c : all) {
        if (c.id == customerId) {
            CustomerDialog dlg(&c, this);
            if (dlg.exec() == QDialog::Accepted) {
                QString err;
                const auto updated = dlg.customer();
                if (!manager_.updateCustomer(updated, &err)) {
                    UiHelpers::showErrorArabic(this, QStringLiteral("خطأ"), err);
                } else {
                    UiHelpers::showToast(this, QStringLiteral("تم تحديث بيانات العميل «%1»").arg(updated.name), ToastType::Success);
                }
            }
            return;
        }
    }
}

void CustomersPage::deleteCustomerById(int customerId) {
    if (!UiHelpers::confirmArabic(
            this,
            QStringLiteral("حذف العميل"),
            QStringLiteral("هل تريد حذف هذا العميل؟\nسيتم الاحتفاظ بفواتير المبيعات السابقة في السجل."))) {
        return;
    }
    QString err;
    if (!manager_.deleteCustomer(customerId, &err)) {
        UiHelpers::showErrorArabic(this, QStringLiteral("خطأ"), err);
    } else {
        UiHelpers::showToast(this, QStringLiteral("تم حذف سجل العميل"), ToastType::Warning);
    }
}

} // namespace FlowerShop::UI
