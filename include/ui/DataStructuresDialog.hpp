#pragma once

#include "services/ShopManager.hpp"
#include <QDialog>

namespace FlowerShop::UI {

/**
 * @brief عارض تفاعلي حي لهياكل البيانات اليدوية (للعرض الأكاديمي وتوثيق البنية الداخلية)
 */
class DataStructuresDialog : public QDialog {
    Q_OBJECT

public:
    explicit DataStructuresDialog(const Services::ShopManager& manager, QWidget* parent = nullptr);
};

} // namespace FlowerShop::UI
