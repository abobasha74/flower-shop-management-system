#pragma once

#include "models/Product.hpp"
#include <QDialog>
#include <QStringList>
#include <memory>

namespace Ui {
class ProductDialog;
}

namespace FlowerShop::UI {

/**
 * @brief نافذة إضافة وتعديل المنتج مع اختيار الصورة ومعاينتها
 */
class ProductDialog : public QDialog {
    Q_OBJECT

public:
    explicit ProductDialog(const QString& appRoot,
                           const QStringList& existingCategories,
                           const Models::Product* productToEdit = nullptr,
                           QWidget* parent = nullptr);
    ~ProductDialog() override;

    Models::Product product() const;

private slots:
    void onChooseImage();
    void onResetImage();
    void onSave();

private:
    void refreshPreview();

    std::unique_ptr<Ui::ProductDialog> ui_;
    QString appRoot_;
    Models::Product editingProduct_;
    bool isEditMode_ = false;
    QString currentImagePath_;
};

} // namespace FlowerShop::UI
