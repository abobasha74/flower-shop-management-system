#include "ui/StockAdjustDialog.hpp"
#include "ui/IconFactory.hpp"
#include "ui/ThemePalette.hpp"
#include "ui/UiHelpers.hpp"

#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLocale>
#include <QPushButton>
#include <QVBoxLayout>
#include <algorithm>

namespace FlowerShop::UI {

StockAdjustDialog::StockAdjustDialog(const Models::Product& product, QWidget* parent)
    : QDialog(parent), product_(product) {
    setLayoutDirection(Qt::RightToLeft);
    setWindowTitle(QStringLiteral("تحديث المخزون"));
    resize(440, 325);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 20, 20, 20);
    layout->setSpacing(14);

    auto* titleLbl = new QLabel(QStringLiteral("تعديل مخزون: ") + product.name, this);
    titleLbl->setProperty("sectionTitle", true);
    layout->addWidget(titleLbl);

    auto* card = new QFrame(this);
    card->setProperty("card", true);
    auto* form = new QFormLayout(card);
    form->setContentsMargins(16, 16, 16, 16);
    form->setSpacing(12);

    auto* currentLbl = new QLabel(QStringLiteral("%1 وحدة").arg(product.quantity), card);
    currentLbl->setStyleSheet(QStringLiteral("font-weight: 800; color: %1;").arg(Theme::DarkSage));
    form->addRow(QStringLiteral("الرصيد الحالي:"), currentLbl);

    modeCombo_ = new QComboBox(card);
    modeCombo_->addItem(QStringLiteral("إضافة كمية جديدة (توريد)"), QStringLiteral("توريد"));
    modeCombo_->addItem(QStringLiteral("خصم كمية (تالف / هالك)"), QStringLiteral("تالف"));
    modeCombo_->addItem(QStringLiteral("تعيين الكمية الفعلية مباشرة"), QStringLiteral("تعديل يدوي"));
    form->addRow(QStringLiteral("نوع الحركة:"), modeCombo_);

    amountSpin_ = new QSpinBox(card);
    amountSpin_->setLocale(QLocale::c());
    amountSpin_->setRange(0, 100000);
    amountSpin_->setValue(5);
    form->addRow(QStringLiteral("الكمية:"), amountSpin_);

    resultLabel_ = new QLabel(card);
    resultLabel_->setStyleSheet(QStringLiteral("font-weight: 800; color: %1;").arg(Theme::SuccessText));
    form->addRow(QStringLiteral("الرصيد بعد التحديث:"), resultLabel_);

    noteEdit_ = new QLineEdit(card);
    noteEdit_->setPlaceholderText(QStringLiteral("مثال: توريد شحنة صباحية جديدة"));
    form->addRow(QStringLiteral("ملاحظة / سبب:"), noteEdit_);

    layout->addWidget(card);

    auto* btnRow = new QHBoxLayout();
    btnRow->addStretch();
    auto* cancelBtn = new QPushButton(QStringLiteral("إلغاء"), this);
    cancelBtn->setCursor(Qt::PointingHandCursor);
    auto* saveBtn = new QPushButton(QStringLiteral("حفظ التحديث"), this);
    saveBtn->setProperty("btnVariant", "primary");
    saveBtn->setIcon(IconFactory::icon(AppIcon::Check, Qt::white, 15));
    saveBtn->setCursor(Qt::PointingHandCursor);

    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
    connect(saveBtn, &QPushButton::clicked, this, &QDialog::accept);
    connect(modeCombo_, &QComboBox::currentIndexChanged, this, &StockAdjustDialog::updatePreview);
    connect(amountSpin_, &QSpinBox::valueChanged, this, &StockAdjustDialog::updatePreview);

    btnRow->addWidget(cancelBtn);
    btnRow->addWidget(saveBtn);
    layout->addLayout(btnRow);

    UiHelpers::applyCardShadows(this);
    updatePreview();
}

void StockAdjustDialog::updatePreview() {
    const int nq = newQuantity();
    resultLabel_->setText(QStringLiteral("%1 وحدة").arg(nq));
}

int StockAdjustDialog::newQuantity() const {
    const int idx = modeCombo_->currentIndex();
    const int val = amountSpin_->value();
    if (idx == 0) {
        return product_.quantity + val;
    }
    if (idx == 1) {
        return std::max(0, product_.quantity - val);
    }
    return std::max(0, val);
}

QString StockAdjustDialog::movementType() const {
    return modeCombo_->currentData().toString();
}

QString StockAdjustDialog::note() const {
    return noteEdit_->text().trimmed();
}

} // namespace FlowerShop::UI
