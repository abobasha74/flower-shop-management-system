#pragma once

#include "ui/ToastWidget.hpp"
#include <QPixmap>
#include <QString>
#include <QWidget>

namespace FlowerShop::UI {

/**
 * @brief أدوات مساعدة للواجهة الرسومية العربية (صور المنتجات، الظلال، التنبيهات، تطبيق السمة)
 */
class UiHelpers {
public:
    static QPixmap loadProductPixmap(const QString& relativeOrAbsPath,
                                     const QString& appRoot,
                                     int width,
                                     int height,
                                     int cornerRadius = 12);

    static QPixmap loadLogoPixmap(const QString& relativeOrAbsPath,
                                  const QString& appRoot,
                                  int size);

    static void applyCardShadow(QWidget* widget, qreal blurRadius = 18.0, int yOffset = 4, int alpha = 18);
    static void applyCardShadows(QWidget* root);

    static void applySavedTheme(const QString& themeKey, int fontPointSize);
    static QString savedThemeKey();
    static int savedFontPointSize();

    static void showToast(QWidget* contextWidget, const QString& message, ToastType type = ToastType::Success);

    static bool confirmArabic(QWidget* parent, const QString& title, const QString& message);
    static void showInfoArabic(QWidget* parent, const QString& title, const QString& message);
    static void showWarningArabic(QWidget* parent, const QString& title, const QString& message);
    static void showErrorArabic(QWidget* parent, const QString& title, const QString& message);
};

} // namespace FlowerShop::UI
