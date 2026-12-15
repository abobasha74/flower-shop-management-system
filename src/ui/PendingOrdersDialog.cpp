#include "ui/PendingOrdersDialog.hpp"
#include "ui/IconFactory.hpp"
#include "ui/ThemePalette.hpp"
#include "ui/UiHelpers.hpp"
#include "utils/ArabicUtils.hpp"

#include <QFrame>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

namespace FlowerShop::UI {

PendingOrdersDialog::PendingOrdersDialog(Services::ShopManager& manager, QWidget* parent)
    : QDialog(parent), manager_(manager) {
    setLayoutDirection(Qt::RightToLeft);
    setWindowTitle(QStringLiteral("طابور الطلبات المعلقة (Queue - FIFO)"));
    resize(860, 480);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 20, 20, 20);
    layout->setSpacing(14);

    // Header Card
    auto* headCard = new QFrame(this);
    headCard->setProperty("card", true);
    auto* headLay = new QVBoxLayout(headCard);
    headLay->setContentsMargins(16, 14, 16, 14);
    headLay->setSpacing(4);

    auto* titleRow = new QHBoxLayout();
    auto* header = new QLabel(QStringLiteral("طابور الطلبات المعلقة (الأول دخولاً يُجهز أولاً - FIFO)"), headCard);
    header->setProperty("sectionTitle", true);
    auto* countBadge = new QLabel(QStringLiteral("%1 طلب في الانتظار").arg(manager_.pendingOrdersCount()), headCard);
    countBadge->setProperty("badge", manager_.pendingOrdersCount() > 0 ? "blush" : "sage");
    titleRow->addWidget(header);
    titleRow->addStretch();
    titleRow->addWidget(countBadge);

    auto* sub = new QLabel(
        QStringLiteral("تُحفظ الطلبات المعلقة في هيكل بيانات الطابور (Queue) لضمان ترتيب الخدمة العادل وإمكانية استعادتها لنقطة البيع."),
        headCard);
    sub->setProperty("muted", true);
    sub->setWordWrap(true);

    headLay->addLayout(titleRow);
    headLay->addWidget(sub);
    layout->addWidget(headCard);

    // Table Card
    auto* tableCard = new QFrame(this);
    tableCard->setProperty("card", true);
    auto* tableLay = new QVBoxLayout(tableCard);
    tableLay->setContentsMargins(14, 14, 14, 14);

    table_ = new QTableWidget(tableCard);
    table_->setColumnCount(8);
    table_->setHorizontalHeaderLabels({
        QStringLiteral("الترتيب"),
        QStringLiteral("رقم التذكرة"),
        QStringLiteral("الحالة"),
        QStringLiteral("العميل"),
        QStringLiteral("طريقة الدفع"),
        QStringLiteral("الأصناف"),
        QStringLiteral("الإجمالي"),
        QStringLiteral("وقت التعليق")
    });
    table_->horizontalHeader()->setSectionResizeMode(5, QHeaderView::Stretch);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setAlternatingRowColors(true);
    table_->verticalHeader()->setVisible(false);
    table_->verticalHeader()->setDefaultSectionSize(46);
    tableLay->addWidget(table_);
    layout->addWidget(tableCard, 1);

    auto* btnRow = new QHBoxLayout();
    auto* dequeueBtn = new QPushButton(QStringLiteral("استدعاء الطلب التالي لنقطة البيع (Dequeue)"), this);
    dequeueBtn->setProperty("btnVariant", "primary");
    dequeueBtn->setIcon(IconFactory::icon(AppIcon::Queue, Qt::white, 16));
    dequeueBtn->setCursor(Qt::PointingHandCursor);
    connect(dequeueBtn, &QPushButton::clicked, this, &PendingOrdersDialog::onDequeueNext);

    auto* cancelOrderBtn = new QPushButton(QStringLiteral("إلغاء الطلب المحدد"), this);
    cancelOrderBtn->setProperty("btnVariant", "danger");
    cancelOrderBtn->setIcon(IconFactory::icon(AppIcon::Trash, Theme::color(Theme::Danger), 15));
    cancelOrderBtn->setCursor(Qt::PointingHandCursor);
    connect(cancelOrderBtn, &QPushButton::clicked, this, &PendingOrdersDialog::onCancelSelected);

    auto* closeBtn = new QPushButton(QStringLiteral("إغلاق"), this);
    closeBtn->setCursor(Qt::PointingHandCursor);
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::reject);

    btnRow->addWidget(dequeueBtn);
    btnRow->addWidget(cancelOrderBtn);
    btnRow->addStretch();
    btnRow->addWidget(closeBtn);
    layout->addLayout(btnRow);

    refreshTable();
    UiHelpers::applyCardShadows(this);
}

void PendingOrdersDialog::refreshTable() {
    table_->setRowCount(0);
    int row = 0;
    const QString currency = manager_.settings().currency;
    manager_.pendingOrdersQueue().forEach([&](const Models::PendingOrder& po) {
        table_->insertRow(row);
        auto* posItem = new QTableWidgetItem(QStringLiteral("#%1").arg(row + 1));
        posItem->setData(Qt::UserRole, po.ticketId);
        posItem->setTextAlignment(Qt::AlignCenter);
        if (row == 0) {
            posItem->setForeground(Theme::color(Theme::DarkSage));
            QFont pf = posItem->font();
            pf.setBold(true);
            posItem->setFont(pf);
        }

        auto* statusWrap = new QWidget(table_);
        auto* sl = new QHBoxLayout(statusWrap);
        sl->setContentsMargins(6, 4, 6, 4);
        auto* statusLbl = new QLabel(
            row == 0 ? QStringLiteral("التالي للتجهيز") : QStringLiteral("قيد الانتظار"),
            statusWrap);
        statusLbl->setProperty("badge", row == 0 ? "blush" : "sage");
        statusLbl->setAlignment(Qt::AlignCenter);
        statusLbl->setMinimumWidth(statusLbl->sizeHint().width() + 26);
        sl->addWidget(statusLbl, 0, Qt::AlignCenter);
        statusWrap->setMinimumWidth(statusLbl->minimumWidth() + 14);

        QStringList summary;
        for (std::size_t i = 0; i < po.items.size(); ++i) {
            summary << QStringLiteral("%1 ×%2").arg(po.items[i].productName).arg(po.items[i].quantity);
        }

        table_->setItem(row, 0, posItem);
        table_->setItem(row, 1, new QTableWidgetItem(QStringLiteral("T-%1").arg(po.ticketId)));
        table_->setCellWidget(row, 2, statusWrap);
        table_->setItem(row, 3, new QTableWidgetItem(po.customerName));
        table_->setItem(row, 4, new QTableWidgetItem(po.paymentMethod.isEmpty() ? QStringLiteral("نقدي") : po.paymentMethod));
        table_->setItem(row, 5, new QTableWidgetItem(summary.join(QStringLiteral("، "))));

        auto* totItem = new QTableWidgetItem(Utils::ArabicUtils::formatCurrency(po.total(), currency));
        totItem->setForeground(Theme::color(Theme::DarkSage));
        QFont tf = totItem->font();
        tf.setBold(true);
        totItem->setFont(tf);
        table_->setItem(row, 6, totItem);
        table_->setItem(row, 7, new QTableWidgetItem(Utils::ArabicUtils::formatDisplayDateTime(po.createdAt)));
        ++row;
    });
    table_->resizeColumnsToContents();
    table_->horizontalHeader()->setSectionResizeMode(5, QHeaderView::Stretch);
}

void PendingOrdersDialog::onDequeueNext() {
    QString err;
    const auto nextOrder = manager_.dequeueNextPendingOrder(&err);
    if (!nextOrder.has_value()) {
        UiHelpers::showInfoArabic(this, QStringLiteral("الطابور فارغ"), QStringLiteral("لا توجد طلبات معلقة في الطابور حالياً."));
        return;
    }
    dequeued_ = nextOrder;
    accept();
}

void PendingOrdersDialog::onCancelSelected() {
    const int row = table_->currentRow();
    if (row < 0) {
        UiHelpers::showWarningArabic(this, QStringLiteral("تنبيه"), QStringLiteral("يرجى تحديد طلب من الجدول لإلغائه."));
        return;
    }
    const int ticketId = table_->item(row, 0)->data(Qt::UserRole).toInt();
    if (!UiHelpers::confirmArabic(this, QStringLiteral("تأكيد الإلغاء"),
                                  QStringLiteral("هل تريد حذف الطلب المعلق T-%1 من الطابور؟").arg(ticketId))) {
        return;
    }
    QString err;
    manager_.removePendingOrderByTicket(ticketId, &err);
    refreshTable();
}

} // namespace FlowerShop::UI
