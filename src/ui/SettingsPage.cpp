#include "ui/SettingsPage.hpp"
#include "ui/DataStructuresDialog.hpp"
#include "ui/IconFactory.hpp"
#include "ui/ThemePalette.hpp"
#include "ui/UiHelpers.hpp"
#include "utils/PathUtils.hpp"

#include <QDate>
#include <QFileDialog>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLocale>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

namespace FlowerShop::UI {

SettingsPage::SettingsPage(Services::ShopManager& manager, QWidget* parent)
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
    root->setContentsMargins(24, 16, 24, 20);
    root->setSpacing(14);

    // Card 1: Store Information & Preferences
    auto* shopCard = new QFrame(container);
    shopCard->setProperty("card", true);
    auto* shopLay = new QVBoxLayout(shopCard);
    shopLay->setContentsMargins(18, 14, 18, 14);
    shopLay->setSpacing(12);

    auto* shopTitle = new QLabel(QStringLiteral("معلومات المتجر والهوية"), shopCard);
    shopTitle->setProperty("sectionTitle", true);
    shopLay->addWidget(shopTitle);

    auto* split = new QHBoxLayout();
    split->setSpacing(22);

    auto* form = new QFormLayout();
    form->setSpacing(10);
    shopNameEdit_ = new QLineEdit(shopCard);
    shopPhoneEdit_ = new QLineEdit(shopCard);
    shopAddressEdit_ = new QLineEdit(shopCard);
    shopEmailEdit_ = new QLineEdit(shopCard);
    currencyEdit_ = new QLineEdit(shopCard);
    footerMessageEdit_ = new QLineEdit(shopCard);
    thresholdSpin_ = new QSpinBox(shopCard);
    thresholdSpin_->setLocale(QLocale::c());
    thresholdSpin_->setRange(1, 500);
    taxEnabledCheck_ = new QCheckBox(QStringLiteral("تفعيل الضريبة"), shopCard);
    taxRateSpin_ = new QDoubleSpinBox(shopCard);
    taxRateSpin_->setRange(0.0, 100.0);
    taxRateSpin_->setDecimals(2);
    taxRateSpin_->setSuffix(QStringLiteral(" %"));

    form->addRow(QStringLiteral("اسم محل الزهور:"), shopNameEdit_);
    form->addRow(QStringLiteral("رقم الهاتف:"), shopPhoneEdit_);
    form->addRow(QStringLiteral("العنوان:"), shopAddressEdit_);
    form->addRow(QStringLiteral("البريد الإلكتروني:"), shopEmailEdit_);
    form->addRow(QStringLiteral("العملة:"), currencyEdit_);
    form->addRow(QStringLiteral("رسالة التذييل:"), footerMessageEdit_);
    form->addRow(QStringLiteral("حد تنبيه انخفاض المخزون:"), thresholdSpin_);
    form->addRow(QStringLiteral("الضريبة:"), taxEnabledCheck_);
    form->addRow(QStringLiteral("نسبة الضريبة:"), taxRateSpin_);
    split->addLayout(form, 2);

    auto* logoPanel = new QFrame(shopCard);
    logoPanel->setProperty("ivoryCard", true);
    logoPanel->setFixedWidth(220);
    auto* logoLay = new QVBoxLayout(logoPanel);
    logoLay->setContentsMargins(14, 12, 14, 12);
    logoLay->setSpacing(8);

    auto* logoTitle = new QLabel(QStringLiteral("شعار المتجر"), logoPanel);
    logoTitle->setAlignment(Qt::AlignCenter);
    logoTitle->setStyleSheet(QStringLiteral("font-weight: 700; color: %1;").arg(Theme::DarkSage));
    logoPreview_ = new QLabel(logoPanel);
    logoPreview_->setFixedSize(104, 104);
    logoPreview_->setAlignment(Qt::AlignCenter);

    auto* chooseLogoBtn = new QPushButton(QStringLiteral("اختيار شعار جديد"), logoPanel);
    chooseLogoBtn->setProperty("btnVariant", "softSage");
    chooseLogoBtn->setIcon(IconFactory::icon(AppIcon::Image, Theme::color(Theme::DarkSage), 15));
    chooseLogoBtn->setCursor(Qt::PointingHandCursor);
    auto* resetLogoBtn = new QPushButton(QStringLiteral("الشعار الافتراضي"), logoPanel);
    resetLogoBtn->setCursor(Qt::PointingHandCursor);

    logoLay->addWidget(logoTitle);
    logoLay->addWidget(logoPreview_, 0, Qt::AlignCenter);
    logoLay->addWidget(chooseLogoBtn);
    logoLay->addWidget(resetLogoBtn);
    split->addWidget(logoPanel);

    shopLay->addLayout(split);

    auto* saveRow = new QHBoxLayout();
    saveRow->addStretch();
    auto* saveBtn = new QPushButton(QStringLiteral("حفظ معلومات المتجر"), shopCard);
    saveBtn->setProperty("btnVariant", "primary");
    saveBtn->setIcon(IconFactory::icon(AppIcon::Check, Qt::white, 16));
    saveBtn->setCursor(Qt::PointingHandCursor);
    saveRow->addWidget(saveBtn);
    shopLay->addLayout(saveRow);

    root->addWidget(shopCard);

    // Card 2: Theme, Language & Application Information
    auto* appCard = new QFrame(container);
    appCard->setProperty("card", true);
    auto* appLay = new QVBoxLayout(appCard);
    appLay->setContentsMargins(18, 14, 18, 14);
    appLay->setSpacing(12);

    auto* appTitle = new QLabel(QStringLiteral("المظهر واللغة ومعلومات التطبيق"), appCard);
    appTitle->setProperty("sectionTitle", true);
    appLay->addWidget(appTitle);

    auto* appGrid = new QHBoxLayout();
    appGrid->setSpacing(20);

    auto* themeForm = new QFormLayout();
    themeForm->setSpacing(10);

    themeCombo_ = new QComboBox(appCard);
    themeCombo_->addItem(QStringLiteral("الأخضر المريمي الفاخر (Luxury Floral)"), QStringLiteral("luxury_sage"));
    themeCombo_->addItem(QStringLiteral("الوردي المخملي الهادئ (Soft Blush)"), QStringLiteral("blush_floral"));

    fontSizeCombo_ = new QComboBox(appCard);
    fontSizeCombo_->addItem(QStringLiteral("قياسي (10 نقاط)"), 10);
    fontSizeCombo_->addItem(QStringLiteral("مريح أكبر (11 نقطة)"), 11);

    languageCombo_ = new QComboBox(appCard);
    languageCombo_->addItem(QStringLiteral("العربية (RTL)"), QStringLiteral("ar"));
    languageCombo_->addItem(QStringLiteral("English (LTR)"), QStringLiteral("en"));

    invoiceFormatCombo_ = new QComboBox(appCard);
    invoiceFormatCombo_->addItem(QStringLiteral("A4 - فاتورة احترافية"), QStringLiteral("A4"));
    invoiceFormatCombo_->addItem(QStringLiteral("A5 - فاتورة صغيرة"), QStringLiteral("A5"));
    invoiceFormatCombo_->addItem(QStringLiteral("إيصال حراري 80 مم"), QStringLiteral("Thermal80"));
    invoiceFormatCombo_->addItem(QStringLiteral("إيصال حراري 58 مم"), QStringLiteral("Thermal58"));

    receiptFormatCombo_ = new QComboBox(appCard);
    receiptFormatCombo_->addItem(QStringLiteral("A4 - إيصال احترافي"), QStringLiteral("A4"));
    receiptFormatCombo_->addItem(QStringLiteral("A5 - إيصال صغير"), QStringLiteral("A5"));
    receiptFormatCombo_->addItem(QStringLiteral("إيصال حراري 80 مم"), QStringLiteral("Thermal80"));
    receiptFormatCombo_->addItem(QStringLiteral("إيصال حراري 58 مم"), QStringLiteral("Thermal58"));

    themeForm->addRow(QStringLiteral("السمة البصرية (Theme):"), themeCombo_);
    themeForm->addRow(QStringLiteral("حجم خط الواجهة:"), fontSizeCombo_);
    themeForm->addRow(QStringLiteral("لغة النظام:"), languageCombo_);
    themeForm->addRow(QStringLiteral("تنسيق الفاتورة:"), invoiceFormatCombo_);
    themeForm->addRow(QStringLiteral("تنسيق الإيصال:"), receiptFormatCombo_);
    appGrid->addLayout(themeForm, 3);

    auto* infoBox = new QFrame(appCard);
    infoBox->setProperty("ivoryCard", true);
    auto* infoLay = new QVBoxLayout(infoBox);
    infoLay->setContentsMargins(14, 12, 14, 12);
    infoLay->setSpacing(4);

    auto* infoTitle = new QLabel(QStringLiteral("معلومات التطبيق"), infoBox);
    infoTitle->setStyleSheet(QStringLiteral("font-weight: 800; color: %1;").arg(Theme::DarkSage));
    auto* infoBody = new QLabel(
        QStringLiteral("الاسم: نظام إدارة متجر الزهور (الإصدار 1.0)\n"
                       "التقنية: C++17 & Qt 6 Widgets\n"
                       "قاعدة البيانات: SQLite المحلية\n"
                       "هياكل البيانات: LinkedList • BST • Queue • Stack"),
        infoBox);
    infoBody->setProperty("muted", true);
    infoBody->setWordWrap(true);
    infoLay->addWidget(infoTitle);
    infoLay->addWidget(infoBody);
    appGrid->addWidget(infoBox, 2);

    appLay->addLayout(appGrid);
    root->addWidget(appCard);

    // Card 3: Data Management (Backup, Restore & Live Data Structures)
    auto* dbCard = new QFrame(container);
    dbCard->setProperty("card", true);
    auto* dbLay = new QVBoxLayout(dbCard);
    dbLay->setContentsMargins(18, 14, 18, 14);
    dbLay->setSpacing(10);

    auto* dbTitle = new QLabel(QStringLiteral("إدارة البيانات والنسخ الاحتياطي"), dbCard);
    dbTitle->setProperty("sectionTitle", true);
    auto* dbDesc = new QLabel(
        QStringLiteral("حفظ نسخة احتياطية كاملة من قاعدة البيانات (المنتجات، العملاء، الفواتير، حركات المخزون) أو استعادتها أو فحص هياكل البيانات الحية."),
        dbCard);
    dbDesc->setProperty("muted", true);
    dbDesc->setWordWrap(true);

    auto* dbBtns = new QHBoxLayout();
    dbBtns->setSpacing(12);
    auto* backupBtn = new QPushButton(QStringLiteral("إنشاء نسخة احتياطية (Backup)"), dbCard);
    backupBtn->setProperty("btnVariant", "darkSage");
    backupBtn->setIcon(IconFactory::icon(AppIcon::Backup, Qt::white, 16));
    backupBtn->setCursor(Qt::PointingHandCursor);

    auto* restoreBtn = new QPushButton(QStringLiteral("استعادة نسخة احتياطية (Restore)"), dbCard);
    restoreBtn->setProperty("btnVariant", "warning");
    restoreBtn->setIcon(IconFactory::icon(AppIcon::Restore, QColor(QStringLiteral("#8F6422")), 16));
    restoreBtn->setCursor(Qt::PointingHandCursor);

    auto* dsBtn = new QPushButton(QStringLiteral("عارض هياكل البيانات الحية"), dbCard);
    dsBtn->setProperty("btnVariant", "softSage");
    dsBtn->setIcon(IconFactory::icon(AppIcon::DataStructure, Theme::color(Theme::DarkSage), 16));
    dsBtn->setCursor(Qt::PointingHandCursor);

    dbBtns->addWidget(backupBtn);
    dbBtns->addWidget(restoreBtn);
    dbBtns->addWidget(dsBtn);
    dbBtns->addStretch();

    dbLay->addWidget(dbTitle);
    dbLay->addWidget(dbDesc);
    dbLay->addLayout(dbBtns);
    root->addWidget(dbCard);
    root->addStretch();

    scroll->setWidget(container);
    outer->addWidget(scroll);

    connect(chooseLogoBtn, &QPushButton::clicked, this, &SettingsPage::onChooseLogo);
    connect(resetLogoBtn, &QPushButton::clicked, this, &SettingsPage::onResetLogo);
    connect(saveBtn, &QPushButton::clicked, this, &SettingsPage::onSaveSettings);
    connect(themeCombo_, &QComboBox::currentIndexChanged, this, &SettingsPage::onThemeOrFontChanged);
    connect(fontSizeCombo_, &QComboBox::currentIndexChanged, this, &SettingsPage::onThemeOrFontChanged);
    connect(backupBtn, &QPushButton::clicked, this, &SettingsPage::onBackupDatabase);
    connect(restoreBtn, &QPushButton::clicked, this, &SettingsPage::onRestoreDatabase);
    connect(dsBtn, &QPushButton::clicked, this, &SettingsPage::onInspectDataStructures);

    connect(&manager_, &Services::ShopManager::settingsChanged, this, &SettingsPage::refresh);
    connect(&manager_, &Services::ShopManager::dataReloaded, this, &SettingsPage::refresh);

    refresh();
}

void SettingsPage::refresh() {
    const auto s = manager_.settings();
    shopNameEdit_->setText(s.shopName);
    shopPhoneEdit_->setText(s.shopPhone);
    shopAddressEdit_->setText(s.shopAddress);
    shopEmailEdit_->setText(s.shopEmail);
    currencyEdit_->setText(s.currency);
    footerMessageEdit_->setText(s.footerMessage);
    thresholdSpin_->setValue(s.lowStockThreshold);
    taxEnabledCheck_->setChecked(s.taxEnabled);
    taxRateSpin_->setValue(s.taxRate);
    currentLogoPath_ = s.shopLogoPath;
    refreshLogoPreview();

    const int langIdx = languageCombo_->findData(s.language);
    languageCombo_->setCurrentIndex(langIdx >= 0 ? langIdx : 0);
    const int invoiceIdx = invoiceFormatCombo_->findData(s.invoiceFormat);
    invoiceFormatCombo_->setCurrentIndex(invoiceIdx >= 0 ? invoiceIdx : 0);
    const int receiptIdx = receiptFormatCombo_->findData(s.receiptFormat);
    receiptFormatCombo_->setCurrentIndex(receiptIdx >= 0 ? receiptIdx : 0);

    themeCombo_->blockSignals(true);
    const int tIdx = themeCombo_->findData(UiHelpers::savedThemeKey());
    themeCombo_->setCurrentIndex(tIdx >= 0 ? tIdx : 0);
    themeCombo_->blockSignals(false);

    fontSizeCombo_->blockSignals(true);
    const int fIdx = fontSizeCombo_->findData(UiHelpers::savedFontPointSize());
    fontSizeCombo_->setCurrentIndex(fIdx >= 0 ? fIdx : 0);
    fontSizeCombo_->blockSignals(false);
}

void SettingsPage::refreshLogoPreview() {
    logoPreview_->setPixmap(UiHelpers::loadLogoPixmap(currentLogoPath_, manager_.appRoot(), 102));
}

void SettingsPage::onChooseLogo() {
    const QString file = QFileDialog::getOpenFileName(
        this,
        QStringLiteral("اختر شعار المحل"),
        QString(),
        QStringLiteral("ملفات الصور (*.png *.jpg *.jpeg)"));
    if (file.isEmpty()) {
        return;
    }
    QString err;
    const QString rel = Utils::PathUtils::importManagedImage(file, manager_.appRoot(), &err);
    if (rel.isEmpty()) {
        UiHelpers::showErrorArabic(this, QStringLiteral("خطأ"), err);
        return;
    }
    currentLogoPath_ = rel;
    refreshLogoPreview();
}

void SettingsPage::onResetLogo() {
    currentLogoPath_ = Utils::PathUtils::defaultLogoRelativePath();
    refreshLogoPreview();
}

void SettingsPage::onThemeOrFontChanged() {
    const QString themeKey = themeCombo_->currentData().toString();
    const int pt = fontSizeCombo_->currentData().toInt();
    UiHelpers::applySavedTheme(themeKey, pt);
    UiHelpers::showToast(this, QStringLiteral("تم تطبيق المظهر وحفظ التفضيلات"), ToastType::Info);
}

void SettingsPage::onSaveSettings() {
    Models::ShopSettings s;
    s.shopName = shopNameEdit_->text().trimmed();
    s.shopPhone = shopPhoneEdit_->text().trimmed();
    s.shopAddress = shopAddressEdit_->text().trimmed();
    s.shopEmail = shopEmailEdit_->text().trimmed();
    s.currency = currencyEdit_->text().trimmed();
    s.footerMessage = footerMessageEdit_->text().trimmed();
    s.lowStockThreshold = thresholdSpin_->value();
    s.language = languageCombo_->currentData().toString();
    s.invoiceFormat = invoiceFormatCombo_->currentData().toString();
    s.receiptFormat = receiptFormatCombo_->currentData().toString();
    s.taxEnabled = taxEnabledCheck_->isChecked();
    s.taxRate = taxRateSpin_->value();
    s.shopLogoPath = currentLogoPath_;

    QString err;
    if (!manager_.updateSettings(s, &err)) {
        UiHelpers::showErrorArabic(this, QStringLiteral("تعذر الحفظ"), err);
        return;
    }
    UiHelpers::showToast(this, QStringLiteral("تم حفظ إعدادات المتجر وتطبيقها بنجاح"), ToastType::Success);
}

void SettingsPage::onBackupDatabase() {
    const QString path = QFileDialog::getSaveFileName(
        this,
        QStringLiteral("حفظ نسخة احتياطية لقاعدة البيانات"),
        QStringLiteral("FlowerShop_Backup_%1.db").arg(QDate::currentDate().toString(QStringLiteral("yyyyMMdd"))),
        QStringLiteral("قاعدة بيانات SQLite (*.db)"));
    if (path.isEmpty()) {
        return;
    }
    QString err;
    if (!manager_.backupDatabase(path, &err)) {
        UiHelpers::showErrorArabic(this, QStringLiteral("فشل النسخ الاحتياطي"), err);
        return;
    }
    UiHelpers::showInfoArabic(this, QStringLiteral("تم النسخ الاحتياطي"), QStringLiteral("تم حفظ النسخة الاحتياطية لقاعدة البيانات بنجاح."));
}

void SettingsPage::onRestoreDatabase() {
    const QString path = QFileDialog::getOpenFileName(
        this,
        QStringLiteral("اختر ملف النسخة الاحتياطية لاستعادتها"),
        QString(),
        QStringLiteral("قاعدة بيانات SQLite (*.db)"));
    if (path.isEmpty()) {
        return;
    }
    if (!UiHelpers::confirmArabic(
            this,
            QStringLiteral("تأكيد استعادة البيانات"),
            QStringLiteral("سيتم استبدال البيانات الحالية بالبيانات الموجودة في ملف النسخة الاحتياطية المختار.\nهل تريد المتابعة؟"))) {
        return;
    }

    QString err;
    if (!manager_.restoreDatabase(path, &err)) {
        UiHelpers::showErrorArabic(this, QStringLiteral("فشل الاستعادة"), err);
        return;
    }
    UiHelpers::showInfoArabic(this, QStringLiteral("تمت الاستعادة"), QStringLiteral("تمت استعادة قاعدة البيانات وتحديث كافة الشاشات بنجاح."));
}

void SettingsPage::onInspectDataStructures() {
    DataStructuresDialog dlg(manager_, this);
    dlg.exec();
}

} // namespace FlowerShop::UI
