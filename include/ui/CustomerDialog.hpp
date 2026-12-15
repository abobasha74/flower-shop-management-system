#pragma once

#include "models/Customer.hpp"
#include <QDialog>
#include <memory>

namespace Ui {
class CustomerDialog;
}

namespace FlowerShop::UI {

/**
 * @brief نافذة إضافة وتعديل بيانات العملاء
 */
class CustomerDialog : public QDialog {
    Q_OBJECT

public:
    explicit CustomerDialog(const Models::Customer* customerToEdit = nullptr, QWidget* parent = nullptr);
    ~CustomerDialog() override;

    Models::Customer customer() const;

private slots:
    void onSave();

private:
    std::unique_ptr<Ui::CustomerDialog> ui_;
    Models::Customer editingCustomer_;
};

} // namespace FlowerShop::UI
