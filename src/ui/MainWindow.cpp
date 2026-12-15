#include "ui/MainWindow.hpp"
#include "ui/DataStructuresDialog.hpp"
#include "ui/PendingOrdersDialog.hpp"
#include "ui/ThemePalette.hpp"
#include "ui/UiHelpers.hpp"

#include <QDateTime>
#include <QFrame>
#include <QGraphicsOpacityEffect>
#include <QHBoxLayout>
#include <QPropertyAnimation>
#include <QStyle>
#include <QTimer>
#include <QVBoxLayout>

namespace FlowerShop::UI {

MainWindow::MainWindow(Services::ShopManager& manager,
                       QWidget* parent)
    : QMainWindow(parent),
      manager_(manager) {
    setLayoutDirection(Qt::RightToLeft);
    setMinimumSize(1200, 750);
    resize(1420, 860);

    auto* central = new QWidget(this);
    central->setObjectName(QStringLiteral("centralWidget"));
    setCentralWidget(central);

    auto* rootLayout = new QHBoxLayout(central);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    // ==================== Clean White Sidebar (RTL Right) ====================
    auto* sidebar = new QFrame(central);
    sidebar->setObjectName(QStringLiteral("sidebar"));
    sidebar->setFixedWidth(252);
    auto* sideLay = new QVBoxLayout(sidebar);
    sideLay->setContentsMargins(0, 16, 0, 14);
    sideLay->setSpacing(4);

    // Brand Card
    auto* brandCard = new QFrame(sidebar);
    brandCard->setObjectName(QStringLiteral("sidebarBrandCard"));
    auto* brandCardWrap = new QHBoxLayout();
    brandCardWrap->setContentsMargins(12, 0, 12, 10);
    brandCardWrap->addWidget(brandCard);

    auto* brandRow = new QHBoxLayout(brandCard);
    brandRow->setContentsMargins(12, 10, 12, 10);
    brandRow->setSpacing(10);

    brandLogoLbl_ = new QLabel(brandCard);
    brandLogoLbl_->setFixedSize(46, 46);
    brandLogoLbl_->setAlignment(Qt::AlignCenter);

    auto* brandCol = new QVBoxLayout();
    brandCol->setSpacing(2);
    brandTitleLbl_ = new QLabel(QStringLiteral("متجر الزهور"), brandCard);
    brandTitleLbl_->setObjectName(QStringLiteral("brandTitle"));
    brandSubLbl_ = new QLabel(brandCard);
    brandSubLbl_->setObjectName(QStringLiteral("brandSubtitle"));
    brandSubLbl_->setWordWrap(true);
    brandCol->addWidget(brandTitleLbl_);
    brandCol->addWidget(brandSubLbl_);

    brandRow->addWidget(brandLogoLbl_);
    brandRow->addLayout(brandCol, 1);
    sideLay->addLayout(brandCardWrap);

    auto* mainSectionLbl = new QLabel(QStringLiteral("القائمة الرئيسية"), sidebar);
    mainSectionLbl->setObjectName(QStringLiteral("sidebarSectionLabel"));
    sideLay->addWidget(mainSectionLbl);

    navGroup_ = new QButtonGroup(this);
    navGroup_->setExclusive(true);

    struct NavSpec {
        QString label;
        QString subtitle;
        AppIcon icon;
    };
    const QList<NavSpec> navSpecs = {
        {QStringLiteral("لوحة التحكم"), QStringLiteral("ملخص المبيعات اليومية والطلبات وتنبيهات المخزون"), AppIcon::Dashboard},
        {QStringLiteral("إدارة المنتجات"), QStringLiteral("كتالوج الباقات، الأسعار، الصور، والفرز والبحث"), AppIcon::Products},
        {QStringLiteral("نقطة البيع"), QStringLiteral("كاشير احترافي سريع مع الفواتير وطابور الطلبات"), AppIcon::Pos},
        {QStringLiteral("إدارة المخزون"), QStringLiteral("مراقبة الأرصدة، التنبيهات، وسجل الحركات"), AppIcon::Inventory},
        {QStringLiteral("إدارة العملاء"), QStringLiteral("دليل العملاء الدائمين وسجل مشتريات كل عميل"), AppIcon::Customers},
        {QStringLiteral("سجل المبيعات"), QStringLiteral("البحث برقم الفاتورة والتاريخ واستعراض الإيصالات"), AppIcon::SalesHistory},
        {QStringLiteral("التقارير والإحصائيات"), QStringLiteral("تحليل الإيرادات والمبيعات والمخزون وتصدير CSV"), AppIcon::Reports},
        {QStringLiteral("الإعدادات"), QStringLiteral("معلومات المتجر، المظهر، العملة، والنسخ الاحتياطي"), AppIcon::Settings}
    };

    for (int i = 0; i < navSpecs.size(); ++i) {
        if (i == 7) {
            auto* sep = new QFrame(sidebar);
            sep->setFixedHeight(1);
            sep->setStyleSheet(QStringLiteral("background-color: %1; margin: 8px 16px 4px 16px;").arg(Theme::Borders));
            sideLay->addWidget(sep);

            auto* sysLbl = new QLabel(QStringLiteral("النظام والإدارة"), sidebar);
            sysLbl->setObjectName(QStringLiteral("sidebarSectionLabel"));
            sideLay->addWidget(sysLbl);
        }

        const auto& spec = navSpecs.at(i);
        pageTitles_.append(spec.label);
        pageSubtitles_.append(spec.subtitle);
        navIcons_.append(spec.icon);

        auto* btn = new QPushButton(spec.label, sidebar);
        btn->setProperty("navBtn", true);
        btn->setCheckable(true);
        btn->setIconSize(QSize(18, 18));
        btn->setCursor(Qt::PointingHandCursor);
        navGroup_->addButton(btn, i);
        sideLay->addWidget(btn);
        if (i == 0) {
            btn->setChecked(true);
        }
    }

    sideLay->addStretch();

    // Sidebar Footer Card
    auto* footerCard = new QFrame(sidebar);
    footerCard->setObjectName(QStringLiteral("sidebarFooterCard"));
    auto* footerCardWrap = new QHBoxLayout();
    footerCardWrap->setContentsMargins(12, 6, 12, 0);
    footerCardWrap->addWidget(footerCard);

    auto* footLay = new QVBoxLayout(footerCard);
    footLay->setContentsMargins(12, 10, 12, 10);
    footLay->setSpacing(8);

    auto* footerLbl = new QLabel(QStringLiteral("الإصدار 2.0 • C++17 & Qt 6\nنظام كامل يعمل دون اشتراك"), footerCard);
    footerLbl->setObjectName(QStringLiteral("sidebarFooter"));
    footerLbl->setAlignment(Qt::AlignCenter);

    auto* dsQuickBtn = new QPushButton(QStringLiteral("عارض هياكل البيانات"), footerCard);
    dsQuickBtn->setObjectName(QStringLiteral("sidebarDsBtn"));
    dsQuickBtn->setIcon(IconFactory::icon(AppIcon::DataStructure, Theme::color(Theme::DarkSage), 14));
    dsQuickBtn->setCursor(Qt::PointingHandCursor);
    connect(dsQuickBtn, &QPushButton::clicked, this, &MainWindow::onDataStructuresClicked);

    footLay->addWidget(footerLbl);
    footLay->addWidget(dsQuickBtn);
    sideLay->addLayout(footerCardWrap);

    rootLayout->addWidget(sidebar);

    // ==================== Main Content Area ====================
    auto* contentCol = new QVBoxLayout();
    contentCol->setContentsMargins(0, 0, 0, 0);
    contentCol->setSpacing(0);

    // Top Header
    auto* header = new QFrame(central);
    header->setObjectName(QStringLiteral("topHeader"));
    header->setFixedHeight(86);
    auto* headLay = new QHBoxLayout(header);
    headLay->setContentsMargins(18, 10, 18, 10);
    headLay->setSpacing(8);

    auto* titleCol = new QVBoxLayout();
    titleCol->setSpacing(1);

    breadcrumbLbl_ = new QLabel(QStringLiteral("مرحباً بك  •  الرئيسية / ") + pageTitles_.first(), header);
    breadcrumbLbl_->setObjectName(QStringLiteral("breadcrumbLbl"));

    pageTitleLbl_ = new QLabel(pageTitles_.first(), header);
    pageTitleLbl_->setObjectName(QStringLiteral("pageTitle"));

    pageSubtitleLbl_ = new QLabel(pageSubtitles_.first(), header);
    pageSubtitleLbl_->setObjectName(QStringLiteral("pageSubtitle"));

    titleCol->addWidget(breadcrumbLbl_);
    titleCol->addWidget(pageTitleLbl_);
    titleCol->addWidget(pageSubtitleLbl_);
    headLay->addLayout(titleCol, 1);

    // Quick Search Field in Header
    headerSearchEdit_ = new QLineEdit(header);
    headerSearchEdit_->setObjectName(QStringLiteral("headerSearchEdit"));
    headerSearchEdit_->setPlaceholderText(QStringLiteral("بحث سريع عن باقة..."));
    headerSearchEdit_->setClearButtonEnabled(true);
    headerSearchEdit_->setFixedWidth(168);
    headerSearchEdit_->addAction(
        IconFactory::icon(AppIcon::Search, Theme::color(Theme::SecondaryText), 14),
        QLineEdit::LeadingPosition);
    connect(headerSearchEdit_, &QLineEdit::returnPressed, this, &MainWindow::onHeaderSearchSubmitted);
    headLay->addWidget(headerSearchEdit_);

    // Low-stock Notification Indicator Button
    alertBtn_ = new QPushButton(QStringLiteral("0"), header);
    alertBtn_->setIcon(IconFactory::icon(AppIcon::Bell, Theme::color(Theme::DarkText), 15));
    alertBtn_->setCursor(Qt::PointingHandCursor);
    alertBtn_->setToolTip(QStringLiteral("إشعارات تنبيهات المخزون"));
    connect(alertBtn_, &QPushButton::clicked, this, [this]() { navigateTo(3); });
    headLay->addWidget(alertBtn_);

    // Undo Stack Button
    undoBtn_ = new QPushButton(QStringLiteral("تراجع (0)"), header);
    undoBtn_->setProperty("btnVariant", "softBlush");
    undoBtn_->setProperty("compact", true);
    undoBtn_->setIcon(IconFactory::icon(AppIcon::Undo, Theme::color(Theme::DarkBlushText), 15));
    undoBtn_->setCursor(Qt::PointingHandCursor);
    connect(undoBtn_, &QPushButton::clicked, this, &MainWindow::onUndoClicked);
    headLay->addWidget(undoBtn_);

    // Pending Orders Queue Button
    queueBtn_ = new QPushButton(QStringLiteral("المعلقة (0)"), header);
    queueBtn_->setProperty("btnVariant", "primary");
    queueBtn_->setProperty("compact", true);
    queueBtn_->setIcon(IconFactory::icon(AppIcon::Queue, Qt::white, 15));
    queueBtn_->setCursor(Qt::PointingHandCursor);
    queueBtn_->setToolTip(QStringLiteral("طابور الطلبات المعلقة (Queue)"));
    connect(queueBtn_, &QPushButton::clicked, this, &MainWindow::onQueueClicked);
    headLay->addWidget(queueBtn_);

    // Date & Time Pill
    clockLbl_ = new QLabel(header);
    clockLbl_->setObjectName(QStringLiteral("clockLabel"));
    headLay->addWidget(clockLbl_);

    // User / Store Profile Pill
    auto* profilePill = new QFrame(header);
    profilePill->setObjectName(QStringLiteral("profilePill"));
    auto* profLay = new QHBoxLayout(profilePill);
    profLay->setContentsMargins(8, 4, 10, 4);
    profLay->setSpacing(8);

    profileLogoLbl_ = new QLabel(profilePill);
    profileLogoLbl_->setFixedSize(28, 28);
    auto* profTextCol = new QVBoxLayout();
    profTextCol->setSpacing(0);
    profileNameLbl_ = new QLabel(QStringLiteral("مدير المتجر"), profilePill);
    profileNameLbl_->setObjectName(QStringLiteral("profileName"));
    auto* profRoleLbl = new QLabel(QStringLiteral("الإدارة والكاشير"), profilePill);
    profRoleLbl->setObjectName(QStringLiteral("profileRole"));
    profTextCol->addWidget(profileNameLbl_);
    profTextCol->addWidget(profRoleLbl);

    profLay->addWidget(profileLogoLbl_);
    profLay->addLayout(profTextCol);
    headLay->addWidget(profilePill);

    contentCol->addWidget(header);

    // Pages Stack
    stack_ = new QStackedWidget(central);
    stack_->setObjectName(QStringLiteral("pageContainer"));

    dashboardPage_ = new DashboardPage(manager_, stack_);
    productsPage_ = new ProductsPage(manager_, stack_);
    posPage_ = new PosPage(manager_, stack_);
    inventoryPage_ = new InventoryPage(manager_, stack_);
    customersPage_ = new CustomersPage(manager_, stack_);
    salesHistoryPage_ = new SalesHistoryPage(manager_, stack_);
    reportsPage_ = new ReportsPage(manager_, stack_);
    settingsPage_ = new SettingsPage(manager_, stack_);

    stack_->addWidget(dashboardPage_);
    stack_->addWidget(productsPage_);
    stack_->addWidget(posPage_);
    stack_->addWidget(inventoryPage_);
    stack_->addWidget(customersPage_);
    stack_->addWidget(salesHistoryPage_);
    stack_->addWidget(reportsPage_);
    stack_->addWidget(settingsPage_);
    UiHelpers::applyCardShadows(stack_);

    // Ensure opaque cream background on pages so fade transitions never expose dark/gray backing
    for (int i = 0; i < stack_->count(); ++i) {
        if (QWidget* w = stack_->widget(i)) {
            w->setAutoFillBackground(true);
            QPalette pal = w->palette();
            pal.setColor(QPalette::Window, Theme::color(Theme::CreamBackground));
            w->setPalette(pal);
        }
    }
    contentCol->addWidget(stack_, 1);
    rootLayout->addLayout(contentCol, 1);

    connect(navGroup_, &QButtonGroup::idClicked, this, &MainWindow::navigateTo);
    connect(dashboardPage_, &DashboardPage::navigateToPage, this, &MainWindow::navigateTo);
    connect(dashboardPage_, &DashboardPage::quickAddProductRequested, this, [this]() {
        navigateTo(1);
        productsPage_->openAddProductDialog();
    });
    connect(dashboardPage_, &DashboardPage::quickAddCustomerRequested, this, [this]() {
        navigateTo(4);
        customersPage_->openAddCustomerDialog();
    });

    connect(&manager_, &Services::ShopManager::undoStackChanged, this, &MainWindow::updateHeaderIndicators);
    connect(&manager_, &Services::ShopManager::pendingQueueChanged, this, &MainWindow::updateHeaderIndicators);
    connect(&manager_, &Services::ShopManager::productsChanged, this, &MainWindow::updateHeaderIndicators);
    connect(&manager_, &Services::ShopManager::inventoryChanged, this, &MainWindow::updateHeaderIndicators);
    connect(&manager_, &Services::ShopManager::settingsChanged, this, [this]() {
        updateBranding();
        updateHeaderIndicators();
    });
    connect(&manager_, &Services::ShopManager::dataReloaded, this, [this]() {
        updateBranding();
        updateHeaderIndicators();
    });

    auto* clockTimer = new QTimer(this);
    connect(clockTimer, &QTimer::timeout, this, &MainWindow::updateClock);
    clockTimer->start(15000);

    refreshNavIcons(0);
    updateBranding();
    updateHeaderIndicators();
    updateClock();
}

void MainWindow::refreshNavIcons(int activeIndex) {
    for (int i = 0; i < navIcons_.size(); ++i) {
        if (QAbstractButton* btn = navGroup_->button(i)) {
            const QColor iconColor = (i == activeIndex)
                                         ? Theme::color(Theme::DarkSage)
                                         : Theme::color(Theme::DarkText);
            btn->setIcon(IconFactory::icon(navIcons_.at(i), iconColor, 18));
        }
    }
}

void MainWindow::navigateTo(int index) {
    if (index < 0 || index >= stack_->count()) {
        return;
    }
    const bool changed = (stack_->currentIndex() != index);
    stack_->setCurrentIndex(index);
    if (QAbstractButton* btn = navGroup_->button(index)) {
        btn->setChecked(true);
    }
    refreshNavIcons(index);
    breadcrumbLbl_->setText(QStringLiteral("مرحباً بك  •  الرئيسية / ") + pageTitles_.at(index));
    pageTitleLbl_->setText(pageTitles_.at(index));
    pageSubtitleLbl_->setText(pageSubtitles_.at(index));

    // Lightweight smooth fade-in transition on interactive page switches
    if (changed && isVisible()) {
        if (QWidget* page = stack_->currentWidget()) {
            auto* effect = new QGraphicsOpacityEffect(page);
            effect->setOpacity(0.82);
            page->setGraphicsEffect(effect);
            auto* anim = new QPropertyAnimation(effect, "opacity", page);
            anim->setDuration(110);
            anim->setStartValue(0.82);
            anim->setEndValue(1.0);
            anim->setEasingCurve(QEasingCurve::OutCubic);
            connect(anim, &QPropertyAnimation::finished, page, [page]() {
                page->setGraphicsEffect(nullptr);
            });
            anim->start(QAbstractAnimation::DeleteWhenStopped);
        }
    }
}

void MainWindow::onHeaderSearchSubmitted() {
    const QString query = headerSearchEdit_->text().trimmed();
    if (query.isEmpty()) {
        return;
    }
    navigateTo(1);
    productsPage_->filterBySearch(query);
}

void MainWindow::onUndoClicked() {
    if (!manager_.canUndo()) {
        return;
    }
    const QString desc = manager_.nextUndoDescription();
    if (!UiHelpers::confirmArabic(
            this,
            QStringLiteral("تأكيد التراجع"),
            QStringLiteral("هل تريد التراجع عن آخر عملية مسجلة في المكدس (Stack)؟\n\n%1").arg(desc))) {
        return;
    }
    QString undoneDesc;
    QString err;
    if (!manager_.undoLastAction(&undoneDesc, &err)) {
        UiHelpers::showErrorArabic(this, QStringLiteral("تعذر التراجع"), err);
        return;
    }
    UiHelpers::showToast(this, QStringLiteral("تم التراجع بنجاح عن: ") + undoneDesc, ToastType::Success);
}

void MainWindow::onQueueClicked() {
    PendingOrdersDialog dlg(manager_, this);
    if (dlg.exec() == QDialog::Accepted && dlg.dequeuedOrder().has_value()) {
        navigateTo(2);
        posPage_->loadPendingOrderIntoCart(*dlg.dequeuedOrder());
        UiHelpers::showToast(this, QStringLiteral("تم استدعاء الطلب المعلق إلى سلة نقطة البيع"), ToastType::Info);
    }
}

void MainWindow::onDataStructuresClicked() {
    DataStructuresDialog dlg(manager_, this);
    dlg.exec();
}

void MainWindow::updateHeaderIndicators() {
    const int uCount = manager_.undoCount();
    undoBtn_->setText(QStringLiteral("تراجع (%1)").arg(uCount));
    undoBtn_->setEnabled(uCount > 0);
    undoBtn_->setIcon(IconFactory::icon(
        AppIcon::Undo,
        uCount > 0 ? Theme::color(Theme::DarkBlushText) : QColor(QStringLiteral("#AEB3AC")),
        15));
    undoBtn_->setToolTip(
        uCount > 0
            ? QStringLiteral("تراجع عن: ") + manager_.nextUndoDescription()
            : QStringLiteral("لا توجد عمليات قابلة للتراجع"));

    const int qCount = manager_.pendingOrdersCount();
    queueBtn_->setText(QStringLiteral("المعلقة (%1)").arg(qCount));

    const auto stats = manager_.getDashboardStats();
    const int alertsCount = stats.lowStockProducts + stats.outOfStockProducts;
    alertBtn_->setText(QString::number(alertsCount));
    if (alertsCount > 0) {
        alertBtn_->setProperty("btnVariant", stats.outOfStockProducts > 0 ? "danger" : "warning");
        alertBtn_->setIcon(IconFactory::icon(
            AppIcon::Bell,
            Theme::color(stats.outOfStockProducts > 0 ? Theme::Danger : Theme::Warning),
            15));
        alertBtn_->setToolTip(
            QStringLiteral("تنبيه المخزون: %1 منخفض، %2 نافد — اضغط للعرض")
                .arg(stats.lowStockProducts)
                .arg(stats.outOfStockProducts));
    } else {
        alertBtn_->setProperty("btnVariant", "softSage");
        alertBtn_->setIcon(IconFactory::icon(AppIcon::Bell, Theme::color(Theme::Success), 15));
        alertBtn_->setToolTip(QStringLiteral("المخزون ممتاز — لا توجد تنبيهات"));
    }
    alertBtn_->style()->unpolish(alertBtn_);
    alertBtn_->style()->polish(alertBtn_);
}

void MainWindow::updateBranding() {
    const auto s = manager_.settings();
    brandTitleLbl_->setText(QStringLiteral("متجر الزهور"));
    brandSubLbl_->setText(s.shopName);
    profileNameLbl_->setText(QStringLiteral("مدير المتجر"));
    profileNameLbl_->setToolTip(s.shopName + QStringLiteral(" — ") + s.shopAddress);
    setWindowTitle(QStringLiteral("متجر الزهور — ") + s.shopName);

    const QPixmap logoPm = UiHelpers::loadLogoPixmap(s.shopLogoPath, manager_.appRoot(), 46);
    brandLogoLbl_->setPixmap(logoPm);
    profileLogoLbl_->setPixmap(UiHelpers::loadLogoPixmap(s.shopLogoPath, manager_.appRoot(), 28));
    setWindowIcon(QIcon(logoPm));
}

void MainWindow::updateClock() {
    const QDateTime now = QDateTime::currentDateTime();
    const QString formatted = now.toString(QStringLiteral("yyyy/MM/dd  hh:mm AP"))
                                  .replace(QStringLiteral("AM"), QStringLiteral("ص"))
                                  .replace(QStringLiteral("PM"), QStringLiteral("م"));
    clockLbl_->setText(formatted);
}

} // namespace FlowerShop::UI
