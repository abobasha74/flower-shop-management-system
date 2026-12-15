#include "ui/StatCardWidget.hpp"
#include "ui/ThemePalette.hpp"
#include "ui/UiHelpers.hpp"

#include <QHBoxLayout>
#include <QVBoxLayout>

namespace FlowerShop::UI {

StatCardWidget::StatCardWidget(const QString& title,
                               AppIcon icon,
                               const QColor& accentColor,
                               const QColor& iconBgColor,
                               QWidget* parent)
    : QFrame(parent) {
    setProperty("card", true);
    setLayoutDirection(Qt::RightToLeft);

    auto* mainLay = new QVBoxLayout(this);
    mainLay->setContentsMargins(16, 14, 16, 14);
    mainLay->setSpacing(8);

    auto* topRow = new QHBoxLayout();
    topRow->setSpacing(10);

    iconBadge_ = new QLabel(this);
    iconBadge_->setFixedSize(36, 36);
    iconBadge_->setAlignment(Qt::AlignCenter);
    iconBadge_->setStyleSheet(QStringLiteral(
        "background-color: %1; border-radius: 10px; border: none;").arg(iconBgColor.name()));
    iconBadge_->setPixmap(IconFactory::pixmap(icon, accentColor, 18));

    titleLbl_ = new QLabel(title, this);
    titleLbl_->setProperty("kpiLabel", true);
    titleLbl_->setWordWrap(true);

    topRow->addWidget(iconBadge_);
    topRow->addWidget(titleLbl_, 1);
    mainLay->addLayout(topRow);

    valueLbl_ = new QLabel(QStringLiteral("0"), this);
    valueLbl_->setProperty("kpiValue", true);
    valueLbl_->setStyleSheet(QStringLiteral("font-size: 22px; font-weight: 800; color: %1;").arg(Theme::DarkText));
    mainLay->addWidget(valueLbl_);

    subtitleLbl_ = new QLabel(this);
    subtitleLbl_->setProperty("muted", true);
    subtitleLbl_->setWordWrap(true);
    mainLay->addWidget(subtitleLbl_);

    UiHelpers::applyCardShadow(this, 18.0, 3, 18);
}

void StatCardWidget::setValue(const QString& valueText, const QColor& valueColor) {
    valueLbl_->setText(valueText);
    const QString colorHex = valueColor.isValid() ? valueColor.name() : QString::fromLatin1(Theme::DarkText);
    valueLbl_->setStyleSheet(QStringLiteral("font-size: 22px; font-weight: 800; color: %1;").arg(colorHex));
}

void StatCardWidget::setSubtitle(const QString& subtitleText) {
    subtitleLbl_->setText(subtitleText);
    subtitleLbl_->setVisible(!subtitleText.isEmpty());
}

} // namespace FlowerShop::UI
