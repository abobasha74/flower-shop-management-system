#include "ui/CustomerDialog.hpp"
#include "ui/IconFactory.hpp"
#include "ui/UiHelpers.hpp"
#include "ui_CustomerDialog.h"

namespace FlowerShop::UI {

CustomerDialog::CustomerDialog(const Models::Customer* customerToEdit, QWidget* parent)
    : QDialog(parent), ui_(std::make_unique<Ui::CustomerDialog>()) {
    ui_->setupUi(this);
    setLayoutDirection(Qt::RightToLeft);
    UiHelpers::applyCardShadows(this);

    ui_->saveBtn->setIcon(IconFactory::icon(AppIcon::Check, Qt::white, 16));
    connect(ui_->cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
    connect(ui_->saveBtn, &QPushButton::clicked, this, &CustomerDialog::onSave);

    if (customerToEdit) {
        editingCustomer_ = *customerToEdit;
        setWindowTitle(QStringLiteral("تعديل بيانات العميل"));
        ui_->headerTitle->setText(QStringLiteral("تعديل العميل: ") + editingCustomer_.name);
        ui_->nameEdit->setText(editingCustomer_.name);
        ui_->phoneEdit->setText(editingCustomer_.phone);
        ui_->addressEdit->setText(editingCustomer_.address);
        ui_->notesEdit->setPlainText(editingCustomer_.notes);
    } else {
        setWindowTitle(QStringLiteral("إضافة عميل جديد"));
        ui_->headerTitle->setText(QStringLiteral("إضافة عميل جديد"));
    }
}

CustomerDialog::~CustomerDialog() = default;

void CustomerDialog::onSave() {
    if (ui_->nameEdit->text().trimmed().isEmpty()) {
        UiHelpers::showWarningArabic(this, QStringLiteral("بيانات ناقصة"), QStringLiteral("يرجى إدخال اسم العميل."));
        ui_->nameEdit->setFocus();
        return;
    }
    accept();
}

Models::Customer CustomerDialog::customer() const {
    Models::Customer c = editingCustomer_;
    c.name = ui_->nameEdit->text().trimmed();
    c.phone = ui_->phoneEdit->text().trimmed();
    c.address = ui_->addressEdit->text().trimmed();
    c.notes = ui_->notesEdit->toPlainText().trimmed();
    return c;
}

} // namespace FlowerShop::UI
