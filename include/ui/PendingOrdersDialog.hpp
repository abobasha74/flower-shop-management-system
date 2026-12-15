#pragma once

#include "services/ShopManager.hpp"
#include <QDialog>
#include <QTableWidget>
#include <optional>

namespace FlowerShop::UI {

/**
 * @brief نافذة إدارة طابور الطلبات المعلقة (Queue - FIFO)
 */
class PendingOrdersDialog : public QDialog {
    Q_OBJECT

public:
    explicit PendingOrdersDialog(Services::ShopManager& manager, QWidget* parent = nullptr);

    std::optional<Models::PendingOrder> dequeuedOrder() const { return dequeued_; }

private slots:
    void onDequeueNext();
    void onCancelSelected();

private:
    void refreshTable();

    Services::ShopManager& manager_;
    QTableWidget* table_ = nullptr;
    std::optional<Models::PendingOrder> dequeued_;
};

} // namespace FlowerShop::UI
