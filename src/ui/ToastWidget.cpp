#include "ui/ToastWidget.hpp"
#include "ui/IconFactory.hpp"
#include "ui/ThemePalette.hpp"
#include "ui/UiHelpers.hpp"

#include <QEvent>
#include <QGraphicsOpacityEffect>
#include <QHBoxLayout>

namespace FlowerShop::UI {

ToastWidget::ToastWidget(QWidget* parent)
    : QFrame(parent) {
    setLayoutDirection(Qt::RightToLeft);
    setAttribute(Qt::WA_StyledBackground, true);
    hide();

    if (parent) {
        parent->installEventFilter(this);
    }

    auto* lay = new QHBoxLayout(this);
    lay->setContentsMargins(14, 10, 16, 10);
    lay->setSpacing(10);

    iconLbl_ = new QLabel(this);
    iconLbl_->setFixedSize(26, 26);
    iconLbl_->setAlignment(Qt::AlignCenter);

    textLbl_ = new QLabel(this);
    textLbl_->setStyleSheet(QStringLiteral("font-size: 13px; font-weight: 700; color: %1; border: none; background: transparent;")
                                .arg(Theme::DarkText));

    lay->addWidget(iconLbl_);
    lay->addWidget(textLbl_);

    UiHelpers::applyCardShadow(this, 20.0, 4, 28);

    hideTimer_ = new QTimer(this);
    hideTimer_->setSingleShot(true);
    connect(hideTimer_, &QTimer::timeout, this, [this]() {
        auto* eff = qobject_cast<QGraphicsOpacityEffect*>(graphicsEffect());
        if (!eff) {
            hide();
            return;
        }
        fadeAnim_->stop();
        fadeAnim_->setStartValue(eff->opacity());
        fadeAnim_->setEndValue(0.0);
        disconnect(fadeAnim_, &QPropertyAnimation::finished, nullptr, nullptr);
        connect(fadeAnim_, &QPropertyAnimation::finished, this, &QWidget::hide);
        fadeAnim_->start();
    });

    auto* opacityEff = new QGraphicsOpacityEffect(this);
    opacityEff->setOpacity(0.0);
    setGraphicsEffect(opacityEff);

    fadeAnim_ = new QPropertyAnimation(opacityEff, "opacity", this);
    fadeAnim_->setDuration(180);
    fadeAnim_->setEasingCurve(QEasingCurve::OutCubic);
}

void ToastWidget::showMessage(const QString& message, ToastType type, int durationMs) {
    QString borderHex = QString::fromLatin1(Theme::PrimarySage);
    QString badgeBg = QString::fromLatin1(Theme::SoftSage);
    QColor iconColor = Theme::color(Theme::DarkSage);
    AppIcon iconId = AppIcon::Check;

    switch (type) {
    case ToastType::Success:
        borderHex = QString::fromLatin1(Theme::Success);
        badgeBg = QString::fromLatin1(Theme::SoftSuccessBg);
        iconColor = Theme::color(Theme::Success);
        iconId = AppIcon::Check;
        break;
    case ToastType::Warning:
        borderHex = QString::fromLatin1(Theme::Warning);
        badgeBg = QString::fromLatin1(Theme::SoftWarningBg);
        iconColor = Theme::color(Theme::Warning);
        iconId = AppIcon::Alert;
        break;
    case ToastType::Error:
        borderHex = QString::fromLatin1(Theme::Danger);
        badgeBg = QString::fromLatin1(Theme::SoftDangerBg);
        iconColor = Theme::color(Theme::Danger);
        iconId = AppIcon::Alert;
        break;
    case ToastType::Info:
        borderHex = QString::fromLatin1(Theme::PrimarySage);
        badgeBg = QString::fromLatin1(Theme::SoftSage);
        iconColor = Theme::color(Theme::DarkSage);
        iconId = AppIcon::Flower;
        break;
    }

    setObjectName(QStringLiteral("appToastOverlay"));
    setStyleSheet(QStringLiteral(
        "QFrame#appToastOverlay { background-color: #FFFFFF; border: 1.5px solid %1; border-radius: 12px; }")
        .arg(borderHex));
    iconLbl_->setStyleSheet(QStringLiteral(
        "background-color: %1; border-radius: 8px; border: none;").arg(badgeBg));
    iconLbl_->setPixmap(IconFactory::pixmap(iconId, iconColor, 15));
    textLbl_->setText(message);

    adjustSize();
    reposition();
    show();
    raise();

    if (auto* eff = qobject_cast<QGraphicsOpacityEffect*>(graphicsEffect())) {
        fadeAnim_->stop();
        disconnect(fadeAnim_, &QPropertyAnimation::finished, nullptr, nullptr);
        fadeAnim_->setStartValue(eff->opacity());
        fadeAnim_->setEndValue(1.0);
        fadeAnim_->start();
    }
    hideTimer_->start(durationMs);
}

bool ToastWidget::eventFilter(QObject* watched, QEvent* event) {
    if (watched == parent() && event->type() == QEvent::Resize && isVisible()) {
        reposition();
    }
    return QFrame::eventFilter(watched, event);
}

void ToastWidget::reposition() {
    if (!parentWidget()) {
        return;
    }
    const int margin = 22;
    const int x = margin; // Bottom-left in RTL (end side, clear of right sidebar)
    const int y = parentWidget()->height() - height() - margin;
    move(x, y);
}

} // namespace FlowerShop::UI
