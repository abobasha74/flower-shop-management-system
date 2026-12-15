#pragma once

#include "models/Product.hpp"
#include <QComboBox>
#include <QDialog>
#include <QLabel>
#include <QLineEdit>
#include <QSpinBox>

namespace FlowerShop::UI {

/**
 * @brief نافذة تحديث كمية المخزون وتسجيل سبب الحركة
 */
class StockAdjustDialog : public QDialog {
    Q_OBJECT

public:
    explicit StockAdjustDialog(const Models::Product& product, QWidget* parent = nullptr);

    int newQuantity() const;
    QString movementType() const;
    QString note() const;

private slots:
    void updatePreview();

private:
    Models::Product product_;
    QComboBox* modeCombo_ = nullptr;
    QSpinBox* amountSpin_ = nullptr;
    QLabel* resultLabel_ = nullptr;
    QLineEdit* noteEdit_ = nullptr;
};

} // namespace FlowerShop::UI
