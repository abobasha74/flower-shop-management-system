#pragma once

#include "ui/IconFactory.hpp"
#include <QColor>
#include <QFrame>
#include <QLabel>

namespace FlowerShop::UI {

/**
 * @brief بطاقة مؤشر أداء قابلة لإعادة الاستخدام بتصميم Botanical Elegance
 */
class StatCardWidget : public QFrame {
    Q_OBJECT

public:
    explicit StatCardWidget(const QString& title,
                            AppIcon icon,
                            const QColor& accentColor,
                            const QColor& iconBgColor,
                            QWidget* parent = nullptr);

    void setValue(const QString& valueText, const QColor& valueColor = QColor());
    void setSubtitle(const QString& subtitleText);

private:
    QLabel* titleLbl_ = nullptr;
    QLabel* valueLbl_ = nullptr;
    QLabel* subtitleLbl_ = nullptr;
    QLabel* iconBadge_ = nullptr;
};

} // namespace FlowerShop::UI
