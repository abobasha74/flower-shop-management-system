#include "ui/UiHelpers.hpp"
#include "utils/PathUtils.hpp"

#include <QApplication>
#include <QColor>
#include <QFile>
#include <QFileInfo>
#include <QFont>
#include <QFrame>
#include <QGraphicsDropShadowEffect>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QSettings>

namespace FlowerShop::UI {

namespace {

QPixmap makeRoundedCoverPixmap(const QPixmap& src, int width, int height, int cornerRadius) {
    const qreal dpr = 2.0;
    QPixmap target(static_cast<int>(width * dpr), static_cast<int>(height * dpr));
    target.setDevicePixelRatio(dpr);
    target.fill(Qt::transparent);

    QPainter painter(&target);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);

    QPainterPath clipPath;
    clipPath.addRoundedRect(QRectF(0, 0, width, height), cornerRadius, cornerRadius);
    painter.setClipPath(clipPath);

    if (src.isNull()) {
        painter.fillRect(0, 0, width, height, QColor(QStringLiteral("#FAF7F0")));
        return target;
    }

    const QSize targetPx(static_cast<int>(width * dpr), static_cast<int>(height * dpr));
    QPixmap scaled = src.scaled(targetPx, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
    scaled.setDevicePixelRatio(dpr);

    const double sx = (scaled.width() / dpr - width) / 2.0;
    const double sy = (scaled.height() / dpr - height) / 2.0;
    painter.drawPixmap(QPointF(-sx, -sy), scaled);
    return target;
}

} // namespace

QPixmap UiHelpers::loadProductPixmap(const QString& relativeOrAbsPath,
                                     const QString& appRoot,
                                     int width,
                                     int height,
                                     int cornerRadius) {
    QString resolved = Utils::PathUtils::resolvePath(relativeOrAbsPath, appRoot);
    QPixmap raw;
    if (!resolved.isEmpty() && QFileInfo::exists(resolved)) {
        raw.load(resolved);
    }
    if (raw.isNull()) {
        const QString defaultFile = Utils::PathUtils::resolvePath(Utils::PathUtils::defaultBouquetRelativePath(), appRoot);
        if (QFileInfo::exists(defaultFile)) {
            raw.load(defaultFile);
        }
    }
    if (raw.isNull()) {
        raw.load(QStringLiteral(":/images/default_bouquet.png"));
    }
    return makeRoundedCoverPixmap(raw, width, height, cornerRadius);
}

QPixmap UiHelpers::loadLogoPixmap(const QString& relativeOrAbsPath,
                                  const QString& appRoot,
                                  int size) {
    QString resolved = Utils::PathUtils::resolvePath(relativeOrAbsPath, appRoot);
    QPixmap raw;
    if (!resolved.isEmpty() && QFileInfo::exists(resolved)) {
        raw.load(resolved);
    }
    if (raw.isNull()) {
        const QString defaultLogo = Utils::PathUtils::resolvePath(Utils::PathUtils::defaultLogoRelativePath(), appRoot);
        if (QFileInfo::exists(defaultLogo)) {
            raw.load(defaultLogo);
        }
    }
    if (raw.isNull()) {
        raw.load(QStringLiteral(":/images/logo.png"));
    }
    return makeRoundedCoverPixmap(raw, size, size, size / 2);
}

void UiHelpers::applyCardShadow(QWidget* widget, qreal blurRadius, int yOffset, int alpha) {
    if (!widget) {
        return;
    }
    auto* shadow = new QGraphicsDropShadowEffect(widget);
    shadow->setBlurRadius(blurRadius);
    shadow->setOffset(0, yOffset);
    shadow->setColor(QColor(52, 59, 53, alpha));
    widget->setGraphicsEffect(shadow);
}

void UiHelpers::applyCardShadows(QWidget* root) {
    if (!root) {
        return;
    }

    const auto frames = root->findChildren<QFrame*>();
    for (QFrame* frame : frames) {
        if (!frame->graphicsEffect()
            && (frame->property("card").toBool() || frame->property("ivoryCard").toBool())) {
            applyCardShadow(frame, 16.0, 3, 16);
        }
    }
}

QString UiHelpers::savedThemeKey() {
    QSettings qs(QStringLiteral("FlowerBoutique"), QStringLiteral("FlowerShopManagementSystem"));
    return qs.value(QStringLiteral("ui/theme"), QStringLiteral("luxury_sage")).toString();
}

int UiHelpers::savedFontPointSize() {
    QSettings qs(QStringLiteral("FlowerBoutique"), QStringLiteral("FlowerShopManagementSystem"));
    const int pt = qs.value(QStringLiteral("ui/fontPointSize"), 10).toInt();
    return (pt >= 9 && pt <= 12) ? pt : 10;
}

void UiHelpers::applySavedTheme(const QString& themeKey, int fontPointSize) {
    QSettings qs(QStringLiteral("FlowerBoutique"), QStringLiteral("FlowerShopManagementSystem"));
    qs.setValue(QStringLiteral("ui/theme"), themeKey);
    qs.setValue(QStringLiteral("ui/fontPointSize"), fontPointSize);

    if (qApp) {
        QFont f = qApp->font();
        f.setPointSize(fontPointSize);
        qApp->setFont(f);

        QFile qssFile(QStringLiteral(":/styles/theme.qss"));
        if (qssFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QString qss = QString::fromUtf8(qssFile.readAll());
            if (themeKey == QStringLiteral("blush_floral")) {
                // Soft Blush Floral variant built strictly from the palette's Blush Pink + Sage accents
                qss.replace(QStringLiteral("background-color: #E8EEE5;\n    border-right: 3px solid #657A62;\n    color: #657A62;"),
                            QStringLiteral("background-color: #F8EAED;\n    border-right: 3px solid #8A4D58;\n    color: #8A4D58;"));
                qss.replace(QStringLiteral("QPushButton[chip=\"true\"]:checked {\n    background-color: #4F654C;\n    border-color: #4F654C;"),
                            QStringLiteral("QPushButton[chip=\"true\"]:checked {\n    background-color: #743F4A;\n    border-color: #743F4A;"));
                qss.replace(QStringLiteral("QPushButton[btnVariant=\"primary\"] {\n    background-color: #4F654C;\n    border: 1px solid #4F654C;"),
                            QStringLiteral("QPushButton[btnVariant=\"primary\"] {\n    background-color: #743F4A;\n    border: 1px solid #743F4A;"));
                qss.replace(QStringLiteral("QPushButton[btnVariant=\"primary\"]:hover {\n    background-color: #657A62;\n    border-color: #657A62;"),
                            QStringLiteral("QPushButton[btnVariant=\"primary\"]:hover {\n    background-color: #633640;\n    border-color: #633640;"));
                qss.replace(QStringLiteral("QPushButton[btnVariant=\"primary\"]:pressed {\n    background-color: #3F513D;"),
                            QStringLiteral("QPushButton[btnVariant=\"primary\"]:pressed {\n    background-color: #522E36;"));
            }
            qApp->setStyleSheet(qss);
        }
    }
}

void UiHelpers::showToast(QWidget* contextWidget, const QString& message, ToastType type) {
    if (!contextWidget) {
        return;
    }
    QWidget* host = contextWidget->window();
    if (!host) {
        host = contextWidget;
    }
    auto* toast = host->findChild<ToastWidget*>(QStringLiteral("appToastOverlay"));
    if (!toast) {
        toast = new ToastWidget(host);
        toast->setObjectName(QStringLiteral("appToastOverlay"));
    }
    toast->showMessage(message, type);
}

bool UiHelpers::confirmArabic(QWidget* parent, const QString& title, const QString& message) {
    QMessageBox box(parent);
    box.setLayoutDirection(Qt::RightToLeft);
    box.setWindowTitle(title);
    box.setText(message);
    box.setIcon(QMessageBox::Question);

    QPushButton* yesBtn = box.addButton(QStringLiteral("نعم، تأكيد"), QMessageBox::AcceptRole);
    yesBtn->setProperty("btnVariant", "primary");
    QPushButton* noBtn = box.addButton(QStringLiteral("إلغاء"), QMessageBox::RejectRole);
    box.setDefaultButton(noBtn);

    box.exec();
    return box.clickedButton() == yesBtn;
}

void UiHelpers::showInfoArabic(QWidget* parent, const QString& title, const QString& message) {
    QMessageBox box(parent);
    box.setLayoutDirection(Qt::RightToLeft);
    box.setWindowTitle(title);
    box.setText(message);
    box.setIcon(QMessageBox::Information);
    QPushButton* okBtn = box.addButton(QStringLiteral("حسناً"), QMessageBox::AcceptRole);
    okBtn->setProperty("btnVariant", "primary");
    box.exec();
}

void UiHelpers::showWarningArabic(QWidget* parent, const QString& title, const QString& message) {
    QMessageBox box(parent);
    box.setLayoutDirection(Qt::RightToLeft);
    box.setWindowTitle(title);
    box.setText(message);
    box.setIcon(QMessageBox::Warning);
    QPushButton* okBtn = box.addButton(QStringLiteral("مفهوم"), QMessageBox::AcceptRole);
    okBtn->setProperty("btnVariant", "warning");
    box.exec();
}

void UiHelpers::showErrorArabic(QWidget* parent, const QString& title, const QString& message) {
    QMessageBox box(parent);
    box.setLayoutDirection(Qt::RightToLeft);
    box.setWindowTitle(title);
    box.setText(message);
    box.setIcon(QMessageBox::Critical);
    QPushButton* okBtn = box.addButton(QStringLiteral("إغلاق"), QMessageBox::AcceptRole);
    okBtn->setProperty("btnVariant", "danger");
    box.exec();
}

} // namespace FlowerShop::UI
