#pragma once

#include "services/ShopManager.hpp"
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QCheckBox>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QWidget>

namespace FlowerShop::UI {

/**
 * @brief شاشة إعدادات المتجر، المظهر، معلومات التطبيق، والنسخ الاحتياطي واستعادة قاعدة البيانات
 */
class SettingsPage : public QWidget {
    Q_OBJECT

public:
    explicit SettingsPage(Services::ShopManager& manager, QWidget* parent = nullptr);

public slots:
    void refresh();

private slots:
    void onChooseLogo();
    void onResetLogo();
    void onSaveSettings();
    void onThemeOrFontChanged();
    void onBackupDatabase();
    void onRestoreDatabase();
    void onInspectDataStructures();

private:
    void refreshLogoPreview();

    Services::ShopManager& manager_;
    QLineEdit* shopNameEdit_ = nullptr;
    QLineEdit* shopPhoneEdit_ = nullptr;
    QLineEdit* shopAddressEdit_ = nullptr;
    QLineEdit* shopEmailEdit_ = nullptr;
    QLineEdit* currencyEdit_ = nullptr;
    QLineEdit* footerMessageEdit_ = nullptr;
    QCheckBox* taxEnabledCheck_ = nullptr;
    QDoubleSpinBox* taxRateSpin_ = nullptr;
    QSpinBox* thresholdSpin_ = nullptr;
    QComboBox* themeCombo_ = nullptr;
    QComboBox* fontSizeCombo_ = nullptr;
    QComboBox* languageCombo_ = nullptr;
    QComboBox* invoiceFormatCombo_ = nullptr;
    QComboBox* receiptFormatCombo_ = nullptr;
    QLabel* logoPreview_ = nullptr;
    QString currentLogoPath_;
};

} // namespace FlowerShop::UI
