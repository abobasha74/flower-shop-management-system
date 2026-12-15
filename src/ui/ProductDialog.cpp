#include "ui/ProductDialog.hpp"
#include "ui/IconFactory.hpp"
#include "ui/ThemePalette.hpp"
#include "ui/UiHelpers.hpp"
#include "ui_ProductDialog.h"
#include "utils/PathUtils.hpp"

#include <QFileDialog>
#include <QLocale>
#include <QSet>

namespace FlowerShop::UI {

ProductDialog::ProductDialog(const QString& appRoot,
                             const QStringList& existingCategories,
                             const Models::Product* productToEdit,
                             QWidget* parent)
    : QDialog(parent),
      ui_(std::make_unique<Ui::ProductDialog>()),
      appRoot_(appRoot) {
    ui_->setupUi(this);
    setLayoutDirection(Qt::RightToLeft);
    UiHelpers::applyCardShadows(this);

    const QStringList defaultCategories = {
        QStringLiteral("بوكيهات كلاسيك"),
        QStringLiteral("بوكيهات فاخرة"),
        QStringLiteral("بوكيهات هدايا"),
        QStringLiteral("تنسيقات موسمية"),
        QStringLiteral("تنسيقات فازات"),
        QStringLiteral("مناسبات وأعياد"),
        QStringLiteral("ورد منفرد")
    };

    QSet<QString> merged;
    for (const auto& c : defaultCategories) {
        merged.insert(c);
    }
    for (const auto& c : existingCategories) {
        if (!c.trimmed().isEmpty()) {
            merged.insert(c.trimmed());
        }
    }
    ui_->categoryCombo->addItems(merged.values());

    ui_->priceSpin->setLocale(QLocale::c());
    ui_->costSpin->setLocale(QLocale::c());
    ui_->quantitySpin->setLocale(QLocale::c());
    ui_->chooseImageBtn->setIcon(IconFactory::icon(AppIcon::Image, Theme::color(Theme::DarkSage), 16));
    ui_->saveBtn->setIcon(IconFactory::icon(AppIcon::Check, Qt::white, 16));

    connect(ui_->hasCostCheck, &QCheckBox::toggled, ui_->costSpin, &QDoubleSpinBox::setEnabled);
    connect(ui_->chooseImageBtn, &QPushButton::clicked, this, &ProductDialog::onChooseImage);
    connect(ui_->resetImageBtn, &QPushButton::clicked, this, &ProductDialog::onResetImage);
    connect(ui_->cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
    connect(ui_->saveBtn, &QPushButton::clicked, this, &ProductDialog::onSave);

    if (productToEdit) {
        isEditMode_ = true;
        editingProduct_ = *productToEdit;
        setWindowTitle(QStringLiteral("تعديل بيانات المنتج"));
        ui_->headerTitle->setText(QStringLiteral("تعديل المنتج #%1: %2").arg(editingProduct_.id).arg(editingProduct_.name));
        ui_->nameEdit->setText(editingProduct_.name);
        ui_->categoryCombo->setCurrentText(editingProduct_.category);
        ui_->priceSpin->setValue(editingProduct_.price);
        if (editingProduct_.costPrice.has_value()) {
            ui_->hasCostCheck->setChecked(true);
            ui_->costSpin->setValue(*editingProduct_.costPrice);
        } else {
            ui_->hasCostCheck->setChecked(false);
            ui_->costSpin->setValue(0.0);
        }
        ui_->quantitySpin->setValue(editingProduct_.quantity);
        ui_->descEdit->setPlainText(editingProduct_.description);
        ui_->availableCheck->setChecked(editingProduct_.available);
        currentImagePath_ = editingProduct_.imagePath;
    } else {
        setWindowTitle(QStringLiteral("إضافة منتج جديد"));
        ui_->headerTitle->setText(QStringLiteral("إضافة باقة أو منتج زهور جديد"));
        ui_->priceSpin->setValue(150.0);
        ui_->costSpin->setValue(80.0);
        ui_->quantitySpin->setValue(10);
        currentImagePath_ = Utils::PathUtils::defaultBouquetRelativePath();
    }

    ui_->costSpin->setEnabled(ui_->hasCostCheck->isChecked());
    refreshPreview();
}

ProductDialog::~ProductDialog() = default;

void ProductDialog::refreshPreview() {
    ui_->imagePreviewLabel->setPixmap(
        UiHelpers::loadProductPixmap(currentImagePath_, appRoot_, 184, 184, 14));
}

void ProductDialog::onChooseImage() {
    const QString file = QFileDialog::getOpenFileName(
        this,
        QStringLiteral("اختر صورة المنتج"),
        QString(),
        QStringLiteral("صور المنتجات (*.png *.jpg *.jpeg)"));
    if (file.isEmpty()) {
        return;
    }

    QString error;
    const QString managedRel = Utils::PathUtils::importManagedImage(file, appRoot_, &error);
    if (managedRel.isEmpty()) {
        UiHelpers::showErrorArabic(this, QStringLiteral("خطأ في الصورة"), error);
        return;
    }
    currentImagePath_ = managedRel;
    refreshPreview();
}

void ProductDialog::onResetImage() {
    currentImagePath_ = Utils::PathUtils::defaultBouquetRelativePath();
    refreshPreview();
}

void ProductDialog::onSave() {
    if (ui_->nameEdit->text().trimmed().isEmpty()) {
        UiHelpers::showWarningArabic(this, QStringLiteral("بيانات ناقصة"), QStringLiteral("يرجى كتابة اسم المنتج باللغة العربية."));
        ui_->nameEdit->setFocus();
        return;
    }
    if (ui_->categoryCombo->currentText().trimmed().isEmpty()) {
        UiHelpers::showWarningArabic(this, QStringLiteral("بيانات ناقصة"), QStringLiteral("يرجى اختيار أو كتابة تصنيف المنتج."));
        ui_->categoryCombo->setFocus();
        return;
    }
    accept();
}

Models::Product ProductDialog::product() const {
    Models::Product p = editingProduct_;
    p.name = ui_->nameEdit->text().trimmed();
    p.category = ui_->categoryCombo->currentText().trimmed();
    p.price = ui_->priceSpin->value();
    if (ui_->hasCostCheck->isChecked()) {
        p.costPrice = ui_->costSpin->value();
    } else {
        p.costPrice.reset();
    }
    p.quantity = ui_->quantitySpin->value();
    p.description = ui_->descEdit->toPlainText().trimmed();
    p.available = ui_->availableCheck->isChecked();
    p.imagePath = currentImagePath_.isEmpty() ? Utils::PathUtils::defaultBouquetRelativePath() : currentImagePath_;
    return p;
}

} // namespace FlowerShop::UI
