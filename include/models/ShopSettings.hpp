#pragma once

#include <QString>

namespace FlowerShop::Models {

/**
 * @brief إعدادات المتجر القابلة للتخصيص والحفظ
 */
struct ShopSettings {
    QString shopName = QStringLiteral("بوتيك وردة للزهور الطبيعية");
    QString shopPhone = QStringLiteral("");
    QString shopAddress = QStringLiteral("القاهرة - مصر الجديدة");
    QString shopEmail;
    QString shopLogoPath = QStringLiteral("assets/logo.png");
    QString currency = QStringLiteral("ج.م");
    int lowStockThreshold = 5;
    QString language = QStringLiteral("ar");
    QString invoiceFormat = QStringLiteral("A4");
    QString receiptFormat = QStringLiteral("A4");
    QString footerMessage = QStringLiteral("شكراً لتعاملكم معنا • زهورنا تُسعد يومكم");
    QString themeColor = QStringLiteral("#657A62");
    bool taxEnabled = false;
    double taxRate = 0.0;
};

} // namespace FlowerShop::Models
