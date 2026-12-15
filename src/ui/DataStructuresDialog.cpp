#include "ui/DataStructuresDialog.hpp"
#include "ui/ThemePalette.hpp"
#include "ui/UiHelpers.hpp"
#include "utils/ArabicUtils.hpp"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTabWidget>
#include <QTextEdit>
#include <QVBoxLayout>

namespace FlowerShop::UI {

DataStructuresDialog::DataStructuresDialog(const Services::ShopManager& manager, QWidget* parent)
    : QDialog(parent) {
    setLayoutDirection(Qt::RightToLeft);
    setWindowTitle(QStringLiteral("فحص هياكل البيانات اليدوية الحية"));
    resize(800, 570);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 20, 20, 20);
    layout->setSpacing(14);

    auto* titleLbl = new QLabel(QStringLiteral("هياكل البيانات والخوارزميات المُنفذة يدوياً في النظام (C++17)"), this);
    titleLbl->setProperty("sectionTitle", true);
    layout->addWidget(titleLbl);

    auto* statsRow = new QHBoxLayout();
    statsRow->setSpacing(12);
    auto makeBadgeCard = [&](const QString& label, const QString& val) {
        auto* card = new QFrame(this);
        card->setProperty("card", true);
        auto* v = new QVBoxLayout(card);
        v->setContentsMargins(14, 12, 14, 12);
        auto* l1 = new QLabel(label, card);
        l1->setProperty("kpiLabel", true);
        auto* l2 = new QLabel(val, card);
        l2->setStyleSheet(QStringLiteral("font-size: 16px; font-weight: 800; color: %1;").arg(Theme::DarkSage));
        v->addWidget(l1);
        v->addWidget(l2);
        statsRow->addWidget(card);
    };

    makeBadgeCard(QStringLiteral("القائمة المترابطة (Linked List)"),
                  QStringLiteral("%1 منتج").arg(manager.productsLinkedList().size()));
    makeBadgeCard(QStringLiteral("شجرة البحث الثنائية (BST)"),
                  QStringLiteral("%1 عقدة | ارتفاع %2")
                      .arg(manager.productBstIndex().size())
                      .arg(manager.productBstIndex().height()));
    makeBadgeCard(QStringLiteral("الطابور (Queue - FIFO)"),
                  QStringLiteral("%1 طلب معلق").arg(manager.pendingOrdersQueue().size()));
    makeBadgeCard(QStringLiteral("المكدس (Stack - LIFO)"),
                  QStringLiteral("%1 عملية للتراجع").arg(manager.undoStack().size()));
    layout->addLayout(statsRow);

    auto* tabs = new QTabWidget(this);

    auto makeViewer = [&](const QString& content) {
        auto* edit = new QTextEdit(tabs);
        edit->setReadOnly(true);
        edit->setPlainText(content);
        return edit;
    };

    // 1. Linked List traversal
    QString listText = QStringLiteral("اجتياز القائمة المترابطة الأحادية SinglyLinkedList<Product>:\n\n");
    int idx = 1;
    manager.productsLinkedList().forEach([&](const Models::Product& p) {
        listText += QStringLiteral("Node #%1 -> [ID: %2 | الاسم: %3 | السعر: %4 | الكمية: %5] -> next\n")
                        .arg(idx++)
                        .arg(p.id)
                        .arg(p.name)
                        .arg(Utils::ArabicUtils::formatCompactCurrency(p.price, manager.settings().currency))
                        .arg(p.quantity);
    });
    listText += QStringLiteral("\n[tail->next = nullptr]");
    tabs->addTab(makeViewer(listText), QStringLiteral("القائمة المترابطة (LinkedList)"));

    // 2. BST in-order traversal
    QString bstText = QStringLiteral("الاجتياز الوسطي لشجرة البحث الثنائية BinarySearchTree<int, Product> (مفهرسة برقم ID):\n\n");
    manager.productBstIndex().inorderTraversal([&](int key, const Models::Product& p) {
        bstText += QStringLiteral("Key=%1 -> %2 (المخزون: %3، المبيعات: %4)\n")
                       .arg(key)
                       .arg(p.name)
                       .arg(p.quantity)
                       .arg(p.totalSold);
    });
    tabs->addTab(makeViewer(bstText), QStringLiteral("شجرة البحث الثنائية (BST)"));

    // 3. Queue traversal
    QString qText = QStringLiteral("محتويات طابور الطلبات المعلقة Queue<PendingOrder> من المقدمة (Front) إلى المؤخرة (Rear):\n\n");
    if (manager.pendingOrdersQueue().isEmpty()) {
        qText += QStringLiteral("(الطابور فارغ حالياً - يمكنك تعليق أي طلب من شاشة نقطة البيع لإضافته هنا)");
    } else {
        int qPos = 1;
        manager.pendingOrdersQueue().forEach([&](const Models::PendingOrder& po) {
            qText += QStringLiteral("#%1 [تذكرة T-%2] العميل: %3 | عدد الأصناف: %4 | الإجمالي: %5\n")
                         .arg(qPos++)
                         .arg(po.ticketId)
                         .arg(po.customerName)
                         .arg(po.items.size())
                         .arg(Utils::ArabicUtils::formatCompactCurrency(po.total(), manager.settings().currency));
        });
    }
    tabs->addTab(makeViewer(qText), QStringLiteral("الطابور (Queue)"));

    // 4. Stack traversal
    QString sText = QStringLiteral("محتويات مكدس التراجع Stack<UndoAction> من القمة (Top - الأحدث) إلى القاع:\n\n");
    if (manager.undoStack().isEmpty()) {
        sText += QStringLiteral("(المكدس فارغ حالياً - قم بإضافة أو تعديل أو حذف منتج أو تعديل مخزون لتسجيل العمليات هنا)");
    } else {
        int sPos = 1;
        manager.undoStack().forEach([&](const Models::UndoAction& act) {
            sText += QStringLiteral("Top-%1: %2 (%3)\n")
                         .arg(sPos++)
                         .arg(act.description)
                         .arg(Utils::ArabicUtils::formatDisplayDateTime(act.timestamp));
        });
    }
    tabs->addTab(makeViewer(sText), QStringLiteral("المكدس (Stack)"));

    layout->addWidget(tabs, 1);

    auto* closeRow = new QHBoxLayout();
    closeRow->addStretch();
    auto* closeBtn = new QPushButton(QStringLiteral("إغلاق"), this);
    closeBtn->setProperty("btnVariant", "primary");
    closeBtn->setCursor(Qt::PointingHandCursor);
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);
    closeRow->addWidget(closeBtn);
    layout->addLayout(closeRow);
    UiHelpers::applyCardShadows(this);
}

} // namespace FlowerShop::UI
