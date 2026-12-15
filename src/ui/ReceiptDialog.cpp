#include "ui/ReceiptDialog.hpp"
#include "ui/IconFactory.hpp"
#include "ui/ThemePalette.hpp"
#include "ui/UiHelpers.hpp"
#include "utils/ArabicUtils.hpp"
#include "utils/PathUtils.hpp"

#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QLabel>
#include <QPrintDialog>
#include <QPrinter>
#include <QPushButton>
#include <QPageLayout>
#include <QPageSize>
#include <QMarginsF>
#include <QPainter>
#include <QPdfWriter>
#include <QScopedPointer>
#include <QTextDocument>
#include <QVBoxLayout>
#include <algorithm>

namespace FlowerShop::UI {

ReceiptDialog::ReceiptDialog(const Models::Sale& sale,
                             const Models::ShopSettings& settings,
                             const QString& appRoot,
                             QWidget* parent)
    : QDialog(parent), sale_(sale), settings_(settings), appRoot_(appRoot) {
    setLayoutDirection(Qt::RightToLeft);
    setWindowTitle(QStringLiteral("فاتورة بيع رقم ") + sale_.receiptNumber);
    setMinimumSize(620, 760);
    resize(680, 820);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 20, 20, 20);
    layout->setSpacing(12);

    auto* titleLbl = new QLabel(QStringLiteral("إيصال مبيعات إلكتروني — ") + sale_.receiptNumber, this);
    titleLbl->setProperty("sectionTitle", true);
    layout->addWidget(titleLbl);

    viewer_ = new QTextBrowser(this);
    viewer_->setStyleSheet(QStringLiteral(
        "QTextBrowser { background-color: %1; border: 1px solid %2; border-radius: 14px; padding: 12px; }")
        .arg(Theme::PureWhite, Theme::Borders));
    viewer_->setHtml(buildReceiptHtml());
    layout->addWidget(viewer_, 1);

    auto* btnRow = new QHBoxLayout();
    auto* pdfBtn = new QPushButton(QStringLiteral("حفظ كملف PDF"), this);
    pdfBtn->setProperty("btnVariant", "darkSage");
    pdfBtn->setIcon(IconFactory::icon(AppIcon::Export, Qt::white, 16));
    pdfBtn->setCursor(Qt::PointingHandCursor);
    connect(pdfBtn, &QPushButton::clicked, this, &ReceiptDialog::onSavePdf);

    auto* printBtn = new QPushButton(QStringLiteral("طباعة الفاتورة"), this);
    printBtn->setProperty("btnVariant", "primary");
    printBtn->setIcon(IconFactory::icon(AppIcon::Receipt, Qt::white, 16));
    printBtn->setCursor(Qt::PointingHandCursor);
    connect(printBtn, &QPushButton::clicked, this, &ReceiptDialog::onPrint);

    auto* closeBtn = new QPushButton(QStringLiteral("إغلاق"), this);
    closeBtn->setCursor(Qt::PointingHandCursor);
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);

    btnRow->addWidget(pdfBtn);
    btnRow->addWidget(printBtn);
    btnRow->addStretch();
    btnRow->addWidget(closeBtn);
    layout->addLayout(btnRow);
}

QString ReceiptDialog::buildReceiptHtmlLegacy() const {
    QString logoUrl;
    const QString resolvedLogo = Utils::PathUtils::resolvePath(settings_.shopLogoPath, appRoot_);
    if (!resolvedLogo.isEmpty() && QFile::exists(resolvedLogo)) {
        logoUrl = QUrl::fromLocalFile(resolvedLogo).toString();
    } else {
        logoUrl = QStringLiteral("qrc:/images/logo.png");
    }

    QString rowsHtml;
    for (const auto& it : sale_.items) {
        rowsHtml += QStringLiteral(R"HTML(
            <tr>
                <td class="product-name">%1</td>
                <td class="number">%2</td>
                <td class="number">%3</td>
                <td class="number total-cell">%4</td>
            </tr>
        )HTML")
                        .arg(it.productName.toHtmlEscaped())
                        .arg(it.quantity)
                        .arg(Utils::ArabicUtils::formatCurrency(it.unitPrice, settings_.currency))
                        .arg(Utils::ArabicUtils::formatCurrency(it.totalPrice, settings_.currency));
    }

    QString discountRow;
    if (sale_.discount > 0.001) {
        discountRow = QStringLiteral(R"HTML(
            <tr>
                <td class="summary-label">الخصم</td>
                <td class="summary-value discount">- %1</td>
            </tr>
        )HTML").arg(Utils::ArabicUtils::formatCurrency(sale_.discount, settings_.currency));
    }

    QString notesHtml;
    if (!sale_.notes.trimmed().isEmpty()) {
        notesHtml = QStringLiteral(
            "<div class=\"notes\"><span class=\"notes-label\">ملاحظات الفاتورة</span>"
            "<div class=\"notes-body\">%1</div></div>")
                        .arg(sale_.notes.toHtmlEscaped());
    }

    const bool thermal = settings_.invoiceFormat == QStringLiteral("Thermal80")
                         || settings_.invoiceFormat == QStringLiteral("Thermal58");
    const bool thermal80 = settings_.invoiceFormat == QStringLiteral("Thermal80");
    const bool thermal58 = settings_.invoiceFormat == QStringLiteral("Thermal58");

    QString fontSize = QStringLiteral("10.5pt");
    QString bodyPadding = QStringLiteral("12px");
    QString tablePadding = QStringLiteral("7px 6px");
    QString headerLogo = QStringLiteral("76");
    QString titleSize = QStringLiteral("18pt");
    if (settings_.invoiceFormat == QStringLiteral("A5")) {
        fontSize = QStringLiteral("9.5pt");
        bodyPadding = QStringLiteral("8px");
        tablePadding = QStringLiteral("5px 4px");
        headerLogo = QStringLiteral("58");
        titleSize = QStringLiteral("15pt");
    } else if (thermal80) {
        fontSize = QStringLiteral("8.2pt");
        bodyPadding = QStringLiteral("4px");
        tablePadding = QStringLiteral("4px 2px");
        headerLogo = QStringLiteral("42");
        titleSize = QStringLiteral("11pt");
    }
    if (thermal58) {
        fontSize = QStringLiteral("7.4pt");
        bodyPadding = QStringLiteral("2px");
        tablePadding = QStringLiteral("3px 1px");
        headerLogo = QStringLiteral("34");
        titleSize = QStringLiteral("9.5pt");
    }

    const QString logoBlock = thermal58
        ? QString()
        : QStringLiteral("<td class=\"brand-logo\"><img src=\"%1\" width=\"%2\" height=\"%2\" /></td>")
              .arg(logoUrl).arg(headerLogo);
    return QStringLiteral(R"HTML(
        <html dir="rtl">
        <body class="%16" style="font-family:'Cairo','Tajawal','Segoe UI',Tahoma; color:#26332B; direction:rtl; margin:0; font-size:%17; line-height:1.38;">
            <div class="header-accent"></div>
            <table class="brand-header" width="100%" cellspacing="0" cellpadding="0">
                <tr>
                    %22
                    <td class="brand-copy">
                        <div class="shop-name">%2</div>
                        <div class="shop-contact">%3</div>
                        <div class="shop-contact">هاتف: %4%14</div>
                    </td>
                    <td class="invoice-mark">
                        <div class="invoice-label">فاتورة مبيعات</div>
                        <div class="paid-label">مدفوعة</div>
                    </td>
                </tr>
            </table>

            <table class="invoice-meta" width="100%" cellspacing="0" cellpadding="0">
                <tr>
                    <td class="meta-primary">
                        <div class="meta-label">رقم الفاتورة</div>
                        <div class="meta-value">%5</div>
                    </td>
                    <td>
                        <div class="meta-label">التاريخ والوقت</div>
                        <div class="meta-value">%6</div>
                    </td>
                    <td>
                        <div class="meta-label">العميل</div>
                        <div class="meta-value">%7</div>
                    </td>
                    <td>
                        <div class="meta-label">طريقة الدفع</div>
                        <div class="meta-value">%8</div>
                    </td>
                </tr>
            </table>

            <table class="items-table" width="100%" cellspacing="0" cellpadding="0">
                <thead>
                    <tr>
                        <th class="product-name">المنتج</th>
                        <th class="number">الكمية</th>
                        <th class="number">سعر الوحدة</th>
                        <th class="number">الإجمالي</th>
                    </tr>
                </thead>
                <tbody>
                    %9
                </tbody>
            </table>

            <table class="bottom-area" width="100%" cellspacing="0" cellpadding="0">
                <tr>
                    <td class="bottom-left">%13</td>
                    <td class="bottom-right">
                        <table class="summary-table" width="100%" cellspacing="0" cellpadding="0">
                            <tr>
                                <td class="summary-label">المجموع الفرعي</td>
                                <td class="summary-value">%10</td>
                            </tr>
                            %11
                            <tr class="grand-total">
                                <td class="summary-label">الإجمالي النهائي</td>
                                <td class="summary-value">%12</td>
                            </tr>
                        </table>
                    </td>
                </tr>
            </table>

            <div class="footer">
                <div class="footer-thanks">%15</div>
                <div class="footer-shop">%2  |  %3  |  هاتف: %4%14</div>
            </div>
        </body>
        </html>
        <style>
            body { background:#FFFFFF; padding:%18; }
            .header-accent { height:5px; background:#657A62; margin-bottom:10px; }
            .brand-header { border-bottom:2px solid #657A62; padding-bottom:10px; }
            .brand-logo { width:%19px; text-align:right; vertical-align:middle; }
            .brand-logo img { object-fit:contain; border:1px solid #D8DED8; border-radius:50%%; padding:3px; }
            .brand-copy { padding:0 12px; vertical-align:middle; }
            .shop-name { font-size:%20; font-weight:800; color:#657A62; margin-bottom:3px; }
            .shop-contact { color:#5D695F; font-size:0.88em; }
            .invoice-mark { width:150px; text-align:left; vertical-align:middle; }
            .invoice-label { font-size:1.25em; font-weight:800; color:#26332B; }
            .paid-label { display:inline-block; margin-top:5px; padding:3px 10px; border:1px solid #657A62; color:#657A62; font-weight:700; }
            .invoice-meta { margin:12px 0; border:1px solid #CCD4CD; background:#F7F9F6; }
            .invoice-meta td { width:25%%; padding:7px 8px; border-left:1px solid #DDE3DD; vertical-align:top; }
            .invoice-meta td:last-child { border-left:none; }
            .meta-label { color:#718076; font-size:0.72em; font-weight:700; margin-bottom:2px; }
            .meta-value { color:#26332B; font-size:0.95em; font-weight:800; }
            .items-table { border-collapse:collapse; margin-top:8px; }
            .items-table th { background:#657A62; color:#FFFFFF; border:1px solid #657A62; padding:%21; font-weight:800; }
            .items-table td { border-bottom:1px solid #DDE3DD; border-left:1px solid #E7ECE7; padding:%21; }
            .items-table td:last-child { border-left:none; }
            .items-table tr:nth-child(even) td { background:#FAFBF9; }
            .product-name { text-align:right; }
            .number { text-align:center; }
            .total-cell { color:#4F654C; font-weight:800; }
            .bottom-area { margin-top:12px; }
            .bottom-left { width:46%%; vertical-align:top; padding-left:10px; }
            .bottom-right { width:54%%; vertical-align:top; }
            .summary-table { border:1px solid #CCD4CD; border-collapse:collapse; }
            .summary-table td { padding:6px 8px; border-bottom:1px solid #E0E6E0; }
            .summary-label { text-align:right; color:#5D695F; }
            .summary-value { text-align:left; font-weight:800; }
            .discount { color:#8A4D58; }
            .grand-total td { background:#657A62; color:#FFFFFF; border-bottom:none; font-size:1.12em; padding:9px 8px; }
            .grand-total .summary-label { color:#FFFFFF; }
            .notes { border:1px solid #D6DDD6; background:#FAFBF9; padding:7px 8px; min-height:42px; }
            .notes-label { color:#657A62; font-size:0.72em; font-weight:800; }
            .notes-body { margin-top:3px; color:#26332B; }
            .footer { margin-top:12px; border-top:1px solid #BFC8BF; text-align:center; padding-top:7px; }
            .footer-thanks { color:#657A62; font-weight:800; margin-bottom:3px; }
            .footer-shop { color:#718076; font-size:0.78em; }
            .thermal .header-accent { height:3px; margin-bottom:5px; }
            .thermal .brand-header { padding-bottom:5px; }
            .thermal .brand-copy { padding:0 4px; }
            .thermal .invoice-mark { width:82px; }
            .thermal .invoice-meta { margin:5px 0; }
            .thermal .invoice-meta td { padding:3px 3px; }
            .thermal .items-table th { padding:%21; }
            .thermal58 .invoice-mark { display:none; }
            .thermal58 .brand-header { text-align:center; }
            .thermal58 .brand-copy { padding:0; text-align:center; }
            .thermal58 .invoice-meta td { width:50%%; }
            .thermal58 .invoice-meta td:nth-child(2), .thermal58 .invoice-meta td:nth-child(4) { display:none; }
            .thermal58 .bottom-area td { display:block; width:100%%; padding:0; }
            .thermal58 .bottom-left { margin-bottom:4px; }
            .thermal58 .footer { margin-top:6px; }
        </style>
    )HTML")
        .arg(logoUrl)
        .arg(settings_.shopName.toHtmlEscaped())
        .arg(settings_.shopAddress.toHtmlEscaped())
        .arg(settings_.shopPhone.toHtmlEscaped())
        .arg(sale_.receiptNumber.toHtmlEscaped())
        .arg(Utils::ArabicUtils::formatDisplayDateTime(sale_.createdAt))
        .arg(sale_.customerName.toHtmlEscaped())
        .arg(sale_.paymentMethod.toHtmlEscaped())
        .arg(rowsHtml)
        .arg(Utils::ArabicUtils::formatCurrency(sale_.subtotal, settings_.currency))
        .arg(discountRow)
        .arg(Utils::ArabicUtils::formatCurrency(sale_.totalAmount, settings_.currency))
        .arg(notesHtml)
        .arg(settings_.shopEmail.isEmpty() ? QString() : QStringLiteral("  |  ") + settings_.shopEmail.toHtmlEscaped())
        .arg(settings_.footerMessage.isEmpty()
                 ? QStringLiteral("شكراً لتعاملكم معنا • زهورنا تُسعد يومكم")
                 : settings_.footerMessage.toHtmlEscaped())
        .arg(thermal ? (thermal58 ? QStringLiteral("thermal thermal58") : QStringLiteral("thermal")) : QStringLiteral("standard"))
        .arg(fontSize)
        .arg(bodyPadding)
        .arg(headerLogo)
        .arg(titleSize)
        .arg(tablePadding)
        .arg(logoBlock);
}

QString ReceiptDialog::buildReceiptHtmlLegacyCommercial() const {
    QString logoUrl;
    const QString resolvedLogo = Utils::PathUtils::resolvePath(settings_.shopLogoPath, appRoot_);
    if (!resolvedLogo.isEmpty() && QFile::exists(resolvedLogo)) {
        logoUrl = QUrl::fromLocalFile(resolvedLogo).toString();
    } else {
        logoUrl = QStringLiteral("qrc:/images/logo.png");
    }

    QString rows;
    for (const auto& item : sale_.items) {
        rows += QStringLiteral(
            "<tr>"
            "<td style=\"text-align:right;padding:7px 6px;border-bottom:1px solid #DDE4DD;\">%1</td>"
            "<td style=\"text-align:center;padding:7px 6px;border-bottom:1px solid #DDE4DD;\">%2</td>"
            "<td style=\"text-align:center;padding:7px 6px;border-bottom:1px solid #DDE4DD;direction:ltr;\">%3</td>"
            "<td style=\"text-align:center;padding:7px 6px;border-bottom:1px solid #DDE4DD;direction:ltr;font-weight:700;color:#4F654C;\">%4</td>"
            "</tr>")
            .arg(item.productName.toHtmlEscaped())
            .arg(item.quantity)
            .arg(Utils::ArabicUtils::formatCurrency(item.unitPrice, settings_.currency).toHtmlEscaped())
            .arg(Utils::ArabicUtils::formatCurrency(item.totalPrice, settings_.currency).toHtmlEscaped());
    }

    QString discountRow;
    if (sale_.discount > 0.001) {
        discountRow = QStringLiteral(
            "<tr><td style=\"padding:5px 0;color:#657A62;text-align:right;\">الخصم</td>"
            "<td style=\"padding:5px 0;color:#8A4D58;text-align:left;font-weight:700;direction:ltr;\">- %1</td></tr>")
            .arg(Utils::ArabicUtils::formatCurrency(sale_.discount, settings_.currency).toHtmlEscaped());
    }

    QString notes;
    if (!sale_.notes.trimmed().isEmpty()) {
        notes = QStringLiteral(
            "<table width=\"100%%\" cellspacing=\"0\" cellpadding=\"0\" style=\"margin-top:10px;\">"
            "<tr><td style=\"border:1px solid #D4DDD4;background:#F7F9F6;padding:8px 10px;\">"
            "<div style=\"font-size:8.5pt;color:#657A62;font-weight:700;\">ملاحظات الفاتورة</div>"
            "<div style=\"margin-top:3px;\">%1</div></td></tr></table>")
            .arg(sale_.notes.toHtmlEscaped());
    }

    const bool thermal = settings_.invoiceFormat == QStringLiteral("Thermal80")
                         || settings_.invoiceFormat == QStringLiteral("Thermal58");
    const bool thermal80 = settings_.invoiceFormat == QStringLiteral("Thermal80");
    const bool thermal58 = settings_.invoiceFormat == QStringLiteral("Thermal58");
    const bool a5 = settings_.invoiceFormat == QStringLiteral("A5");

    const QString fontSize = thermal58 ? QStringLiteral("7.2pt")
                             : (thermal80 ? QStringLiteral("8pt")
                             : (a5 ? QStringLiteral("9.5pt") : QStringLiteral("10.5pt")));
    const QString bodyPadding = thermal58 ? QStringLiteral("2px")
                              : (thermal80 ? QStringLiteral("4px")
                              : (a5 ? QStringLiteral("8px") : QStringLiteral("12px")));
    const QString cellPadding = thermal ? QStringLiteral("4px 2px") : (a5 ? QStringLiteral("5px 4px") : QStringLiteral("7px 6px"));
    const QString logoWidth = thermal58 ? QStringLiteral("0")
                            : (thermal80 ? QStringLiteral("42")
                            : (a5 ? QStringLiteral("58") : QStringLiteral("76")));
    const QString titleSize = thermal58 ? QStringLiteral("10pt")
                            : (thermal80 ? QStringLiteral("12pt")
                            : (a5 ? QStringLiteral("16pt") : QStringLiteral("19pt")));

    const QString logoBlock = thermal58 ? QString()
        : QStringLiteral("<td width=\"%1\" style=\"text-align:right;vertical-align:middle;padding-left:12px;\">"
                         "<img src=\"%2\" width=\"%1\" height=\"%1\" style=\"border:1px solid #D7DFD7;border-radius:50px;padding:3px;\" />"
                         "</td>")
              .arg(logoWidth, logoUrl);

    const QString emailText = settings_.shopEmail.isEmpty()
        ? QString()
        : QStringLiteral("  |  ") + settings_.shopEmail.toHtmlEscaped();
    const QString footerText = settings_.footerMessage.isEmpty()
        ? QStringLiteral("شكراً لتعاملكم معنا")
        : settings_.footerMessage.toHtmlEscaped();
    const QString customerText = sale_.customerName.isEmpty()
        ? QStringLiteral("عميل نقدي")
        : sale_.customerName.toHtmlEscaped();
    const QString paymentText = sale_.paymentMethod.isEmpty()
        ? QStringLiteral("نقدي")
        : sale_.paymentMethod.toHtmlEscaped();

    if (thermal58) {
        QString compactRows;
        for (const auto& item : sale_.items) {
            compactRows += QStringLiteral(
                "<tr>"
                "<td style=\"width:38%;padding:3px 1px;border-bottom:1px solid #D7DDD7;text-align:right;\">%1</td>"
                "<td style=\"width:10%;padding:3px 1px;border-bottom:1px solid #D7DDD7;text-align:center;\">%2</td>"
                "<td style=\"width:24%;padding:3px 1px;border-bottom:1px solid #D7DDD7;text-align:center;direction:ltr;font-size:6.8pt;\">%3</td>"
                "<td style=\"width:28%;padding:3px 1px;border-bottom:1px solid #D7DDD7;text-align:center;direction:ltr;font-size:6.8pt;font-weight:700;\">%4</td>"
                "</tr>")
                .arg(item.productName.toHtmlEscaped())
                .arg(item.quantity)
                .arg(Utils::ArabicUtils::formatCurrency(item.unitPrice, settings_.currency).toHtmlEscaped())
                .arg(Utils::ArabicUtils::formatCurrency(item.totalPrice, settings_.currency).toHtmlEscaped());
        }

        QString compactDiscount;
        if (sale_.discount > 0.001) {
            compactDiscount = QStringLiteral(
                "<tr><td style=\"padding:3px 1px;text-align:right;\">الخصم</td>"
                "<td style=\"padding:3px 1px;text-align:left;direction:ltr;color:#8A4D58;font-weight:700;\">- %1</td></tr>")
                .arg(Utils::ArabicUtils::formatCurrency(sale_.discount, settings_.currency).toHtmlEscaped());
        }

        QString compactNotes;
        if (!sale_.notes.trimmed().isEmpty()) {
            compactNotes = QStringLiteral(
                "<div style=\"margin-top:5px;border-top:1px solid #CDD5CD;padding-top:4px;font-size:6.8pt;\">"
                "<b>ملاحظات:</b> %1</div>")
                .arg(sale_.notes.toHtmlEscaped());
        }

        return QStringLiteral(R"HTML(
            <html dir="rtl">
            <body style="font-family:'Cairo','Tajawal','Segoe UI',Tahoma;direction:rtl;color:#26332B;margin:0;padding:2px;font-size:7.2pt;line-height:1.22;">
                <div style="height:3px;background:#657A62;margin-bottom:4px;"></div>
                <div style="text-align:center;font-size:9.5pt;font-weight:800;color:#657A62;">%1</div>
                <div style="text-align:center;font-size:6.6pt;color:#718076;margin-top:2px;">%2</div>
                <div style="text-align:center;font-size:6.6pt;color:#718076;">هاتف: %3%4</div>
                <table width="100%%" cellspacing="0" cellpadding="0" style="margin-top:5px;border:1px solid #CDD5CD;border-collapse:collapse;font-size:6.8pt;">
                    <tr>
                        <td style="width:50%%;padding:3px;border-left:1px solid #DDE3DD;text-align:right;"><b>رقم الفاتورة</b><br/>%5</td>
                        <td style="width:50%%;padding:3px;text-align:right;"><b>العميل</b><br/>%6</td>
                    </tr>
                    <tr>
                        <td style="padding:3px;border-left:1px solid #DDE3DD;text-align:right;"><b>التاريخ</b><br/>%7</td>
                        <td style="padding:3px;text-align:right;"><b>الدفع</b><br/>%8</td>
                    </tr>
                </table>
                <table width="100%%" cellspacing="0" cellpadding="0" style="margin-top:5px;border-collapse:collapse;">
                    <thead>
                        <tr style="background:#657A62;color:#FFFFFF;">
                            <th style="width:38%%;padding:3px 1px;text-align:right;">المنتج</th>
                            <th style="width:10%%;padding:3px 1px;text-align:center;">الكمية</th>
                            <th style="width:24%%;padding:3px 1px;text-align:center;">الوحدة</th>
                            <th style="width:28%%;padding:3px 1px;text-align:center;">الإجمالي</th>
                        </tr>
                    </thead>
                    <tbody>%9</tbody>
                </table>
                <table width="100%%" cellspacing="0" cellpadding="0" style="margin-top:5px;border:1px solid #CDD5CD;border-collapse:collapse;font-size:6.8pt;">
                    <tr><td style="padding:3px 2px;text-align:right;">المجموع الفرعي</td><td style="padding:3px 2px;text-align:left;direction:ltr;font-weight:700;">%10</td></tr>
                    %11
                    <tr><td style="padding:4px 2px;text-align:right;background:#657A62;color:#FFFFFF;font-weight:800;">الإجمالي النهائي</td><td style="padding:4px 2px;text-align:left;background:#657A62;color:#FFFFFF;direction:ltr;font-weight:800;">%12</td></tr>
                </table>
                %13
                <div style="margin-top:6px;border-top:1px dashed #657A62;text-align:center;padding-top:4px;font-size:6.8pt;color:#657A62;font-weight:700;">%14</div>
            </body>
            </html>
        )HTML")
            .arg(settings_.shopName.toHtmlEscaped())
            .arg(settings_.shopAddress.toHtmlEscaped())
            .arg(settings_.shopPhone.toHtmlEscaped())
            .arg(settings_.shopEmail.isEmpty() ? QString() : QStringLiteral("  |  ") + settings_.shopEmail.toHtmlEscaped())
            .arg(sale_.receiptNumber.toHtmlEscaped())
            .arg(customerText)
            .arg(Utils::ArabicUtils::formatDisplayDateTime(sale_.createdAt).toHtmlEscaped())
            .arg(paymentText)
            .arg(compactRows)
            .arg(Utils::ArabicUtils::formatCurrency(sale_.subtotal, settings_.currency).toHtmlEscaped())
            .arg(compactDiscount)
            .arg(Utils::ArabicUtils::formatCurrency(sale_.totalAmount, settings_.currency).toHtmlEscaped())
            .arg(compactNotes)
            .arg(settings_.footerMessage.isEmpty() ? QStringLiteral("شكراً لتعاملكم معنا") : settings_.footerMessage.toHtmlEscaped());
    }

    return QStringLiteral(R"HTML(
        <html dir="rtl">
        <body style="font-family:'Cairo','Tajawal','Segoe UI',Tahoma;color:#26332B;direction:rtl;margin:0;font-size:%1;line-height:1.38;padding:%2;">
            <div style="height:5px;background:#657A62;margin-bottom:9px;"></div>
            <table width="100%%" cellspacing="0" cellpadding="0" style="border-bottom:2px solid #657A62;padding-bottom:9px;">
                <tr>
                    %3
                    <td style="text-align:right;vertical-align:middle;">
                        <div style="font-size:%4;font-weight:800;color:#657A62;">%5</div>
                        <div style="font-size:0.86em;color:#718076;">%6</div>
                        <div style="font-size:0.86em;color:#718076;">هاتف: %7%8</div>
                    </td>
                    %9
                </tr>
            </table>

            <table width="100%%" cellspacing="0" cellpadding="0" style="margin:11px 0;border:1px solid #CDD5CD;background:#F7F9F6;">
                <tr>
                    <td style="width:25%%;padding:7px 8px;border-left:1px solid #DDE3DD;vertical-align:top;">
                        <div style="font-size:7.5pt;color:#718076;font-weight:700;">رقم الفاتورة</div>
                        <div style="font-weight:800;">%10</div>
                    </td>
                    <td style="width:25%%;padding:7px 8px;border-left:1px solid #DDE3DD;vertical-align:top;">
                        <div style="font-size:7.5pt;color:#718076;font-weight:700;">التاريخ والوقت</div>
                        <div style="font-weight:800;">%11</div>
                    </td>
                    <td style="width:25%%;padding:7px 8px;border-left:1px solid #DDE3DD;vertical-align:top;">
                        <div style="font-size:7.5pt;color:#718076;font-weight:700;">العميل</div>
                        <div style="font-weight:800;">%12</div>
                    </td>
                    <td style="width:25%%;padding:7px 8px;vertical-align:top;">
                        <div style="font-size:7.5pt;color:#718076;font-weight:700;">طريقة الدفع</div>
                        <div style="font-weight:800;">%13</div>
                    </td>
                </tr>
            </table>

            <table width="100%%" cellspacing="0" cellpadding="0" style="border-collapse:collapse;margin-top:8px;">
                <thead>
                    <tr style="background:#657A62;color:#FFFFFF;">
                        <th style="text-align:right;padding:%14;border:1px solid #657A62;">المنتج</th>
                        <th style="text-align:center;padding:%14;border:1px solid #657A62;">الكمية</th>
                        <th style="text-align:center;padding:%14;border:1px solid #657A62;">سعر الوحدة</th>
                        <th style="text-align:center;padding:%14;border:1px solid #657A62;">الإجمالي</th>
                    </tr>
                </thead>
                <tbody>%15</tbody>
            </table>

            <table width="100%%" cellspacing="0" cellpadding="0" style="margin-top:12px;">
                <tr>
                    <td width="46%%" style="vertical-align:top;padding-left:8px;">%16</td>
                    <td width="54%%" style="vertical-align:top;">
                        <table width="100%%" cellspacing="0" cellpadding="0" style="border:1px solid #CDD5CD;border-collapse:collapse;">
                            <tr>
                                <td style="text-align:right;padding:6px 8px;border-bottom:1px solid #E0E6E0;color:#657A62;">المجموع الفرعي</td>
                                <td style="text-align:left;padding:6px 8px;border-bottom:1px solid #E0E6E0;font-weight:800;direction:ltr;">%17</td>
                            </tr>
                            %18
                            <tr>
                                <td style="text-align:right;padding:9px 8px;background:#657A62;color:#FFFFFF;font-size:1.15em;font-weight:800;">الإجمالي النهائي</td>
                                <td style="text-align:left;padding:9px 8px;background:#657A62;color:#FFFFFF;font-size:1.15em;font-weight:800;direction:ltr;">%19</td>
                            </tr>
                        </table>
                    </td>
                </tr>
            </table>

            <div style="margin-top:12px;border-top:1px solid #BFC8BF;text-align:center;padding-top:7px;">
                <div style="color:#657A62;font-weight:800;">%20</div>
                <div style="font-size:8pt;color:#718076;margin-top:3px;">%5  |  %6  |  هاتف: %7%8</div>
            </div>
        </body>
        </html>
    )HTML")
        .arg(fontSize)
        .arg(bodyPadding)
        .arg(logoBlock)
        .arg(titleSize)
        .arg(settings_.shopName.toHtmlEscaped())
        .arg(settings_.shopAddress.toHtmlEscaped())
        .arg(settings_.shopPhone.toHtmlEscaped())
        .arg(emailText)
        .arg(thermal ? QString() : QStringLiteral("<td width=\"150\" style=\"text-align:left;vertical-align:middle;\"><div style=\"font-size:1.15em;font-weight:800;\">فاتورة مبيعات</div><div style=\"margin-top:5px;border:1px solid #657A62;color:#657A62;padding:3px 8px;font-weight:700;display:inline-block;\">مدفوعة</div></td>"))
        .arg(sale_.receiptNumber.toHtmlEscaped())
        .arg(Utils::ArabicUtils::formatDisplayDateTime(sale_.createdAt).toHtmlEscaped())
        .arg(customerText)
        .arg(paymentText)
        .arg(cellPadding)
        .arg(rows)
        .arg(notes)
        .arg(Utils::ArabicUtils::formatCurrency(sale_.subtotal, settings_.currency).toHtmlEscaped())
        .arg(discountRow)
        .arg(Utils::ArabicUtils::formatCurrency(sale_.totalAmount, settings_.currency).toHtmlEscaped())
        .arg(footerText);
}

QString ReceiptDialog::buildReceiptHtml() const {
    QString logoUrl;
    const QString resolvedLogo = Utils::PathUtils::resolvePath(settings_.shopLogoPath, appRoot_);
    if (!resolvedLogo.isEmpty() && QFile::exists(resolvedLogo)) {
        logoUrl = QUrl::fromLocalFile(resolvedLogo).toString();
    } else {
        logoUrl = QStringLiteral("qrc:/images/logo.png");
    }

    const bool thermal58 = settings_.invoiceFormat == QStringLiteral("Thermal58");
    const bool a5 = settings_.invoiceFormat == QStringLiteral("A5");

    if (thermal58) {
        QString compactRows;
        for (const auto& item : sale_.items) {
            compactRows += QStringLiteral(
                "<tr>"
                "<td style=\"width:38%;padding:3px 1px;border-bottom:1px solid #D8DED8;text-align:right;\">%1</td>"
                "<td style=\"width:10%;padding:3px 1px;border-bottom:1px solid #D8DED8;text-align:center;\">%2</td>"
                "<td style=\"width:24%;padding:3px 1px;border-bottom:1px solid #D8DED8;text-align:center;direction:ltr;font-size:6.8pt;\">%3</td>"
                "<td style=\"width:28%;padding:3px 1px;border-bottom:1px solid #D8DED8;text-align:center;direction:ltr;font-size:6.8pt;font-weight:700;\">%4</td>"
                "</tr>")
                .arg(item.productName.toHtmlEscaped())
                .arg(item.quantity)
                .arg(Utils::ArabicUtils::formatCurrency(item.unitPrice, settings_.currency).toHtmlEscaped())
                .arg(Utils::ArabicUtils::formatCurrency(item.totalPrice, settings_.currency).toHtmlEscaped());
        }

        QString discountRow;
        if (sale_.discount > 0.001) {
            discountRow = QStringLiteral(
                "<tr><td style=\"padding:3px 2px;text-align:right;\">الخصم</td>"
                "<td style=\"padding:3px 2px;text-align:left;direction:ltr;color:#8A4D58;font-weight:700;\">- %1</td></tr>")
                .arg(Utils::ArabicUtils::formatCurrency(sale_.discount, settings_.currency).toHtmlEscaped());
        }

        QString notes;
        if (!sale_.notes.trimmed().isEmpty()) {
            notes = QStringLiteral(
                "<div style=\"margin-top:5px;border:1px solid #CDD5CD;padding:4px;text-align:right;\">"
                "<b>الملاحظات:</b> %1</div>")
                .arg(sale_.notes.toHtmlEscaped());
        }

        QString customerCode = sale_.customerId > 0 ? QStringLiteral("#%1").arg(sale_.customerId) : QStringLiteral("-");
        QString itemCount = QString::number(sale_.items.size());

        return QStringLiteral(R"HTML(
            <html dir="rtl">
            <body style="font-family:'Cairo','Tajawal','Segoe UI',Tahoma;color:#26332B;direction:rtl;margin:0;padding:2px;font-size:7.2pt;line-height:1.22;">
                <div style="height:3px;background:#657A62;margin-bottom:4px;"></div>
                <div style="text-align:center;font-size:9.5pt;font-weight:800;color:#657A62;">%1</div>
                <div style="text-align:center;font-size:6.8pt;color:#718076;">فاتورة / Invoice</div>
                <div style="text-align:center;font-size:6.4pt;color:#718076;margin-top:2px;">%2 | هاتف: %3%4</div>

                <table width="100%%" cellspacing="0" cellpadding="0" style="margin-top:5px;border:1px solid #8D9A8F;border-collapse:collapse;font-size:6.8pt;">
                    <tr>
                        <td style="width:50%%;padding:3px;border-left:1px solid #CDD5CD;text-align:right;">
                            <b>بيانات العميل</b><br/>كود العميل: %5<br/>الاسم: %6
                        </td>
                        <td style="width:50%%;padding:3px;text-align:right;">
                            <b>بيانات الفاتورة</b><br/>رقم: %7<br/>التاريخ: %8<br/>الدفع: %9
                        </td>
                    </tr>
                    <tr>
                        <td colspan="2" style="padding:3px;border-top:1px solid #CDD5CD;text-align:right;">
                            <b>البيع:</b> %7 &nbsp; | &nbsp; <b>نوع البيع:</b> بيع &nbsp; | &nbsp; <b>عدد المنتجات:</b> %10
                        </td>
                    </tr>
                </table>
                %11
                <table width="100%%" cellspacing="0" cellpadding="0" style="margin-top:5px;border-collapse:collapse;font-size:6.6pt;">
                    <thead>
                        <tr style="background:#657A62;color:#FFFFFF;">
                            <th style="width:38%%;padding:3px 1px;text-align:right;">المنتج</th>
                            <th style="width:10%%;padding:3px 1px;text-align:center;">الكمية</th>
                            <th style="width:24%%;padding:3px 1px;text-align:center;">الوحدة</th>
                            <th style="width:28%%;padding:3px 1px;text-align:center;">الإجمالي</th>
                        </tr>
                    </thead>
                    <tbody>%12</tbody>
                </table>
                <table width="100%%" cellspacing="0" cellpadding="0" style="margin-top:5px;border:1px solid #CDD5CD;border-collapse:collapse;font-size:6.8pt;">
                    <tr><td style="padding:3px 2px;text-align:right;">الإجمالي الفرعي</td><td style="padding:3px 2px;text-align:left;direction:ltr;font-weight:700;">%13</td></tr>
                    %14
                    <tr><td style="padding:4px 2px;text-align:right;background:#657A62;color:#FFFFFF;font-weight:800;">إجمالي الفاتورة</td><td style="padding:4px 2px;text-align:left;background:#657A62;color:#FFFFFF;direction:ltr;font-weight:800;">%15</td></tr>
                    <tr><td style="padding:3px 2px;text-align:right;">المدفوع</td><td style="padding:3px 2px;text-align:left;direction:ltr;font-weight:700;">%15</td></tr>
                    <tr><td style="padding:3px 2px;text-align:right;">المتبقي</td><td style="padding:3px 2px;text-align:left;direction:ltr;font-weight:700;">0.00 %16</td></tr>
                </table>
                %17
                <div style="margin-top:6px;border-top:1px dashed #657A62;text-align:center;padding-top:4px;font-size:6.8pt;color:#657A62;font-weight:700;">%18</div>
                <div style="text-align:center;font-size:6.2pt;color:#718076;margin-top:2px;">%2 | %19</div>
            </body>
            </html>
        )HTML")
            .arg(settings_.shopName.toHtmlEscaped())
            .arg(settings_.shopAddress.toHtmlEscaped())
            .arg(settings_.shopPhone.toHtmlEscaped())
            .arg(settings_.shopEmail.isEmpty() ? QString() : QStringLiteral("  |  ") + settings_.shopEmail.toHtmlEscaped())
            .arg(customerCode)
            .arg(sale_.customerName.isEmpty() ? QStringLiteral("عميل نقدي") : sale_.customerName.toHtmlEscaped())
            .arg(sale_.receiptNumber.toHtmlEscaped())
            .arg(Utils::ArabicUtils::formatDisplayDateTime(sale_.createdAt).toHtmlEscaped())
            .arg(sale_.paymentMethod.isEmpty() ? QStringLiteral("نقدي") : sale_.paymentMethod.toHtmlEscaped())
            .arg(itemCount)
            .arg(notes.isEmpty() ? QString() : QStringLiteral("<div style=\"margin-top:5px;border:1px solid #CDD5CD;padding:4px;text-align:right;\"><b>الملاحظات:</b> %1</div>").arg(sale_.notes.toHtmlEscaped()))
            .arg(compactRows)
            .arg(Utils::ArabicUtils::formatCurrency(sale_.subtotal, settings_.currency).toHtmlEscaped())
            .arg(discountRow)
            .arg(Utils::ArabicUtils::formatCurrency(sale_.totalAmount, settings_.currency).toHtmlEscaped())
            .arg(settings_.currency.toHtmlEscaped())
            .arg(notes)
            .arg(settings_.footerMessage.isEmpty() ? QStringLiteral("شكراً لتعاملكم معنا") : settings_.footerMessage.toHtmlEscaped())
            .arg(settings_.shopPhone.toHtmlEscaped());
    }

    QString rows;
    for (const auto& item : sale_.items) {
        QString productCode = item.productId > 0 ? QStringLiteral("#%1").arg(item.productId) : QStringLiteral("-");
        QString itemCode = item.id > 0 ? QStringLiteral("#%1").arg(item.id) : QStringLiteral("-");
        rows += QStringLiteral(
            "<tr>"
            "<td style=\"text-align:center;padding:%1;border-bottom:1px solid #D8DED8;direction:ltr;\">%2</td>"
            "<td style=\"text-align:right;padding:%1;border-bottom:1px solid #D8DED8;\">%3</td>"
            "<td style=\"text-align:center;padding:%1;border-bottom:1px solid #D8DED8;direction:ltr;\">%4</td>"
            "<td style=\"text-align:center;padding:%1;border-bottom:1px solid #D8DED8;\">قطعة</td>"
            "<td style=\"text-align:center;padding:%1;border-bottom:1px solid #D8DED8;\">%5</td>"
            "<td style=\"text-align:center;padding:%1;border-bottom:1px solid #D8DED8;direction:ltr;\">%6</td>"
            "<td style=\"text-align:center;padding:%1;border-bottom:1px solid #D8DED8;direction:ltr;font-weight:700;color:#4F654C;\">%7</td>"
            "</tr>")
            .arg(a5 ? QStringLiteral("5px 4px") : QStringLiteral("7px 6px"))
            .arg(productCode)
            .arg(item.productName.toHtmlEscaped())
            .arg(itemCode)
            .arg(item.quantity)
            .arg(Utils::ArabicUtils::formatCurrency(item.unitPrice, settings_.currency).toHtmlEscaped())
            .arg(Utils::ArabicUtils::formatCurrency(item.totalPrice, settings_.currency).toHtmlEscaped());
    }

    QString discountRow;
    if (sale_.discount > 0.001) {
        discountRow = QStringLiteral(
            "<tr><td style=\"padding:5px 8px;text-align:right;color:#657A62;border-bottom:1px solid #E2E7E2;\">الخصم</td>"
            "<td style=\"padding:5px 8px;text-align:left;direction:ltr;color:#8A4D58;border-bottom:1px solid #E2E7E2;font-weight:700;\">- %1</td></tr>")
            .arg(Utils::ArabicUtils::formatCurrency(sale_.discount, settings_.currency).toHtmlEscaped());
    }

    QString notesRow;
    if (!sale_.notes.trimmed().isEmpty()) {
        notesRow = QStringLiteral(
            "<table width=\"100%%\" cellspacing=\"0\" cellpadding=\"0\" style=\"margin:8px 0;border:1px solid #AEB9AE;\">"
            "<tr><td style=\"width:70px;padding:6px 8px;background:#F1F4F1;color:#657A62;font-weight:800;text-align:right;\">الملاحظات</td>"
            "<td style=\"padding:6px 8px;text-align:right;\">%1</td></tr></table>")
            .arg(sale_.notes.toHtmlEscaped());
    }

    QString customerCode = sale_.customerId > 0 ? QStringLiteral("#%1").arg(sale_.customerId) : QStringLiteral("-");
    QString customerName = sale_.customerName.isEmpty() ? QStringLiteral("عميل نقدي") : sale_.customerName.toHtmlEscaped();
    QString paymentMethod = sale_.paymentMethod.isEmpty() ? QStringLiteral("نقدي") : sale_.paymentMethod.toHtmlEscaped();
    QString itemCount = QString::number(sale_.items.size());
    QString dateText = Utils::ArabicUtils::formatDisplayDateTime(sale_.createdAt).toHtmlEscaped();
    QString fontSize = a5 ? QStringLiteral("9.5pt") : QStringLiteral("10.5pt");
    QString bodyPadding = a5 ? QStringLiteral("8px") : QStringLiteral("12px");
    QString titleSize = a5 ? QStringLiteral("16pt") : QStringLiteral("19pt");
    QString logoSize = a5 ? QStringLiteral("58") : QStringLiteral("76");

    return QStringLiteral(R"HTML(
        <html dir="rtl">
        <body style="font-family:'Cairo','Tajawal','Segoe UI',Tahoma;color:#26332B;direction:rtl;margin:0;font-size:%1;line-height:1.38;padding:%2;">
            <div style="height:5px;background:#657A62;margin-bottom:8px;"></div>
            <table width="100%%" cellspacing="0" cellpadding="0" style="padding-bottom:8px;border-bottom:2px solid #657A62;">
                <tr>
                    <td width="%3" style="text-align:right;vertical-align:middle;">
                        <img src="%4" width="%3" height="%3" style="border:1px solid #D7DFD7;border-radius:50px;padding:3px;" />
                    </td>
                    <td style="text-align:center;vertical-align:middle;">
                        <div style="font-size:%5;font-weight:800;color:#657A62;">%6</div>
                        <div style="font-size:0.9em;color:#718076;margin-top:2px;">%7</div>
                        <div style="font-size:0.86em;color:#718076;">هاتف: %8%9</div>
                        <div style="margin-top:5px;font-size:1.2em;font-weight:800;color:#26332B;">فاتورة / Invoice</div>
                    </td>
                    <td width="76" style="text-align:left;vertical-align:middle;">
                        <div style="border:1px solid #657A62;color:#657A62;text-align:center;padding:6px 5px;font-weight:800;">مدفوعة</div>
                    </td>
                </tr>
            </table>

            <table width="100%%" cellspacing="0" cellpadding="0" style="margin:10px 0;border-collapse:collapse;">
                <tr>
                    <td width="33.33%%" style="border:1px solid #8D9A8F;vertical-align:top;padding:7px 8px;">
                        <div style="background:#657A62;color:#FFFFFF;text-align:center;font-weight:800;padding:4px;margin:-7px -8px 6px -8px;">بيانات العميل</div>
                        <div><b>كود العميل:</b> %10</div>
                        <div><b>اسم العميل:</b> %11</div>
                    </td>
                    <td width="33.33%%" style="border:1px solid #8D9A8F;vertical-align:top;padding:7px 8px;border-right:none;border-left:none;">
                        <div style="background:#657A62;color:#FFFFFF;text-align:center;font-weight:800;padding:4px;margin:-7px -8px 6px -8px;">بيانات البيع</div>
                        <div><b>رقم البيع:</b> %12</div>
                        <div><b>نوع البيع:</b> بيع</div>
                        <div><b>عدد المنتجات:</b> %13</div>
                    </td>
                    <td width="33.33%%" style="border:1px solid #8D9A8F;vertical-align:top;padding:7px 8px;">
                        <div style="background:#657A62;color:#FFFFFF;text-align:center;font-weight:800;padding:4px;margin:-7px -8px 6px -8px;">بيانات الفاتورة</div>
                        <div><b>رقم الفاتورة:</b> %12</div>
                        <div><b>التاريخ والوقت:</b> %14</div>
                        <div><b>طريقة الدفع:</b> %15</div>
                        <div><b>حالة الدفع:</b> مدفوعة</div>
                    </td>
                </tr>
            </table>

            %16

            <table width="100%%" cellspacing="0" cellpadding="0" style="border-collapse:collapse;margin-top:8px;">
                <thead>
                    <tr style="background:#657A62;color:#FFFFFF;">
                        <th style="width:10%%;text-align:center;padding:7px 4px;border:1px solid #657A62;">كود المنتج</th>
                        <th style="width:28%%;text-align:right;padding:7px 5px;border:1px solid #657A62;">اسم المنتج</th>
                        <th style="width:10%%;text-align:center;padding:7px 4px;border:1px solid #657A62;">رقم الصنف</th>
                        <th style="width:10%%;text-align:center;padding:7px 4px;border:1px solid #657A62;">الوحدة</th>
                        <th style="width:9%%;text-align:center;padding:7px 4px;border:1px solid #657A62;">الكمية</th>
                        <th style="width:16%%;text-align:center;padding:7px 4px;border:1px solid #657A62;">سعر الوحدة</th>
                        <th style="width:17%%;text-align:center;padding:7px 4px;border:1px solid #657A62;">الإجمالي</th>
                    </tr>
                </thead>
                <tbody>%17</tbody>
            </table>

            <table width="100%%" cellspacing="0" cellpadding="0" style="margin-top:12px;">
                <tr>
                    <td width="48%%" style="vertical-align:bottom;">
                        <div style="height:42px;border:1px solid #CDD5CD;background:#F7F9F6;padding:6px 8px;">
                            <b style=\"color:#657A62;\">إقرار بسيط</b><br/>
                            <span style=\"font-size:8.5pt;color:#718076;\">يرجى الاحتفاظ بهذه الفاتورة للرجوع إليها.</span>
                        </div>
                    </td>
                    <td width="52%%" style="vertical-align:top;padding-right:10px;">
                        <table width="100%%" cellspacing="0" cellpadding="0" style="border:1px solid #CDD5CD;border-collapse:collapse;">
                            <tr><td style="padding:5px 8px;text-align:right;color:#657A62;border-bottom:1px solid #E2E7E2;">الإجمالي الفرعي</td><td style="padding:5px 8px;text-align:left;direction:ltr;font-weight:700;border-bottom:1px solid #E2E7E2;">%18</td></tr>
                            %19
                            <tr><td style="padding:8px 8px;text-align:right;background:#657A62;color:#FFFFFF;font-size:1.12em;font-weight:800;">إجمالي الفاتورة</td><td style="padding:8px 8px;text-align:left;background:#657A62;color:#FFFFFF;font-size:1.12em;font-weight:800;direction:ltr;">%20</td></tr>
                            <tr><td style="padding:5px 8px;text-align:right;border-bottom:1px solid #E2E7E2;">المدفوع</td><td style="padding:5px 8px;text-align:left;direction:ltr;font-weight:700;border-bottom:1px solid #E2E7E2;">%20</td></tr>
                            <tr><td style="padding:5px 8px;text-align:right;">المتبقي</td><td style="padding:5px 8px;text-align:left;direction:ltr;font-weight:700;">0.00 %21</td></tr>
                        </table>
                    </td>
                </tr>
            </table>

            <div style="margin-top:14px;border-top:1px solid #BFC8BF;text-align:center;padding-top:8px;">
                <div style="color:#657A62;font-size:1.05em;font-weight:800;">%22</div>
                <div style="font-size:8.5pt;color:#718076;margin-top:3px;">%6 | %7 | هاتف: %8%9</div>
            </div>
        </body>
        </html>
    )HTML")
        .arg(fontSize)
        .arg(bodyPadding)
        .arg(logoSize)
        .arg(logoUrl)
        .arg(titleSize)
        .arg(settings_.shopName.toHtmlEscaped())
        .arg(settings_.shopAddress.toHtmlEscaped())
        .arg(settings_.shopPhone.toHtmlEscaped())
        .arg(settings_.shopEmail.isEmpty() ? QString() : QStringLiteral("  |  ") + settings_.shopEmail.toHtmlEscaped())
        .arg(customerCode)
        .arg(customerName)
        .arg(sale_.receiptNumber.toHtmlEscaped())
        .arg(itemCount)
        .arg(dateText)
        .arg(paymentMethod)
        .arg(notesRow)
        .arg(rows)
        .arg(Utils::ArabicUtils::formatCurrency(sale_.subtotal, settings_.currency).toHtmlEscaped())
        .arg(discountRow)
        .arg(Utils::ArabicUtils::formatCurrency(sale_.totalAmount, settings_.currency).toHtmlEscaped())
        .arg(settings_.currency.toHtmlEscaped())
        .arg(settings_.footerMessage.isEmpty() ? QStringLiteral("شكراً لتعاملكم معنا") : settings_.footerMessage.toHtmlEscaped());
}

void ReceiptDialog::onPrint() {
    QPrinter printer(QPrinter::HighResolution);
    configurePrinter(printer);
    QPrintDialog dlg(&printer, this);
    dlg.setWindowTitle(QStringLiteral("طباعة الفاتورة"));
    if (dlg.exec() == QDialog::Accepted) {
        QScopedPointer<QTextDocument> document(createReceiptDocument());
        document->print(&printer);
    }
}

void ReceiptDialog::onSavePdf() {
    QString path = QFileDialog::getSaveFileName(
        this,
        QStringLiteral("حفظ الفاتورة بصيغة PDF"),
        sale_.receiptNumber + QStringLiteral(".pdf"),
        QStringLiteral("ملفات PDF (*.pdf)"));
    if (path.isEmpty()) {
        return;
    }
    if (!path.endsWith(QStringLiteral(".pdf"), Qt::CaseInsensitive)) {
        path += QStringLiteral(".pdf");
    }
    QString err;
    if (!exportPdf(path, &err)) {
        UiHelpers::showErrorArabic(this, QStringLiteral("تعذر حفظ PDF"), err);
        return;
    }
    UiHelpers::showInfoArabic(this, QStringLiteral("تم الحفظ"), QStringLiteral("تم حفظ الفاتورة بصيغة PDF بنجاح."));
}

bool ReceiptDialog::exportPdf(const QString& filePath, QString* outError) {
    if (filePath.trimmed().isEmpty()) {
        if (outError) *outError = QStringLiteral("مسار ملف PDF غير صالح.");
        return false;
    }

    QPdfWriter writer(filePath);
    writer.setTitle(QStringLiteral("فاتورة بيع ") + sale_.receiptNumber);
    writer.setCreator(QStringLiteral("Flower Shop Management System"));
    if (settings_.invoiceFormat == QStringLiteral("A5")) {
        writer.setPageSize(QPageSize(QPageSize::A5));
        writer.setPageMargins(QMarginsF(8.0, 8.0, 8.0, 8.0), QPageLayout::Millimeter);
    } else if (settings_.invoiceFormat == QStringLiteral("Thermal80")) {
        writer.setPageSize(QPageSize(QSizeF(80.0, 200.0), QPageSize::Millimeter));
        writer.setPageMargins(QMarginsF(3.0, 3.0, 3.0, 3.0), QPageLayout::Millimeter);
    } else if (settings_.invoiceFormat == QStringLiteral("Thermal58")) {
        writer.setPageSize(QPageSize(QSizeF(58.0, 200.0), QPageSize::Millimeter));
        writer.setPageMargins(QMarginsF(2.0, 2.0, 2.0, 2.0), QPageLayout::Millimeter);
    } else {
        writer.setPageSize(QPageSize(QPageSize::A4));
        writer.setPageMargins(QMarginsF(12.0, 12.0, 12.0, 12.0), QPageLayout::Millimeter);
    }
    writer.setResolution(300);

    QScopedPointer<QTextDocument> document(createReceiptDocument());
    document->setTextWidth(writer.pageLayout().paintRect(QPageLayout::Point).width());
    document->print(&writer);
    return QFile::exists(filePath) && QFileInfo(filePath).size() > 0;
}

void ReceiptDialog::configurePrinter(QPrinter& printer) const {
    if (settings_.invoiceFormat == QStringLiteral("A5")) {
        printer.setPageSize(QPageSize(QPageSize::A5));
        printer.setPageMargins(QMarginsF(8.0, 8.0, 8.0, 8.0), QPageLayout::Millimeter);
    } else if (settings_.invoiceFormat == QStringLiteral("Thermal80")) {
        printer.setPageSize(QPageSize(QSizeF(80.0, 200.0), QPageSize::Millimeter));
        printer.setPageMargins(QMarginsF(3.0, 3.0, 3.0, 3.0), QPageLayout::Millimeter);
    } else if (settings_.invoiceFormat == QStringLiteral("Thermal58")) {
        printer.setPageSize(QPageSize(QSizeF(58.0, 200.0), QPageSize::Millimeter));
        printer.setPageMargins(QMarginsF(2.0, 2.0, 2.0, 2.0), QPageLayout::Millimeter);
    } else {
        printer.setPageSize(QPageSize(QPageSize::A4));
        printer.setPageMargins(QMarginsF(12.0, 12.0, 12.0, 12.0), QPageLayout::Millimeter);
    }
    printer.setPageOrientation(QPageLayout::Portrait);
    printer.setResolution(300);
}

QTextDocument* ReceiptDialog::createReceiptDocument() const {
    auto* document = new QTextDocument();
    const int fontId = QFontDatabase::addApplicationFont(QStringLiteral(":/fonts/Cairo.ttf"));
    QString fontFamily = QStringLiteral("Cairo");
    if (fontId >= 0) {
        const QStringList families = QFontDatabase::applicationFontFamilies(fontId);
        if (!families.isEmpty()) {
            fontFamily = families.first();
        }
    }
    int fontSize = 12;
    double margin = 18.0;
    if (settings_.invoiceFormat == QStringLiteral("Thermal80")) {
        fontSize = 9;
        margin = 6.0;
    } else if (settings_.invoiceFormat == QStringLiteral("Thermal58")) {
        fontSize = 8;
        margin = 4.0;
    } else if (settings_.invoiceFormat == QStringLiteral("A5")) {
        fontSize = 10;
        margin = 12.0;
    }
    document->setDefaultFont(QFont(fontFamily, fontSize));
    document->setDefaultStyleSheet(QStringLiteral(
        "body { direction: rtl; text-align: right; } "
        "td, th { white-space: normal; } "
        "table { page-break-inside: auto; } "
        "tr { page-break-inside: avoid; } "
        "thead { display: table-header-group; }"));
    document->setDocumentMargin(margin);
    document->setHtml(buildReceiptHtml());
    return document;
}

int ReceiptDialog::receiptPageCount(const QRectF& pageRect) const {
    const bool thermal = settings_.invoiceFormat == QStringLiteral("Thermal80")
                         || settings_.invoiceFormat == QStringLiteral("Thermal58");
    const double rowHeight = thermal
        ? (settings_.invoiceFormat == QStringLiteral("Thermal58") ? 20.0 : 24.0)
        : (settings_.invoiceFormat == QStringLiteral("A5") ? 30.0 : 34.0);
    const double reserved = thermal
        ? (settings_.invoiceFormat == QStringLiteral("Thermal58") ? 220.0 : 260.0)
        : (settings_.invoiceFormat == QStringLiteral("A5") ? 250.0 : 270.0);
    const int rowsPerPage = std::max(1, static_cast<int>((pageRect.height() - reserved) / rowHeight));
    return std::max(1, (static_cast<int>(sale_.items.size()) + rowsPerPage - 1) / rowsPerPage);
}

void ReceiptDialog::renderReceiptToPainter(QPainter& painter, const QRectF& pageRect,
                                           int pageIndex, int pageCount) const {
    Q_UNUSED(pageCount);
    painter.save();
    painter.setLayoutDirection(Qt::RightToLeft);

    const bool thermal = settings_.invoiceFormat == QStringLiteral("Thermal80")
                         || settings_.invoiceFormat == QStringLiteral("Thermal58");
    const bool thermal58 = settings_.invoiceFormat == QStringLiteral("Thermal58");
    const QColor sage("#657A62");
    const QColor dark("#26332B");
    const QColor muted("#718076");
    const QColor border("#CDD5CD");
    const QColor pale("#F4F7F3");
    const QColor white("#FFFFFF");

    const double left = pageRect.left();
    const double top = pageRect.top();
    const double width = pageRect.width();
    const double right = left + width;
    double y = top;

    double titlePt = 18.0;
    double bodyPt = 10.5;
    double rowHeight = 34.0;
    double logoSize = 66.0;
    if (settings_.invoiceFormat == QStringLiteral("A5")) {
        titlePt = 15.0; bodyPt = 9.5; rowHeight = 30.0; logoSize = 52.0;
    } else if (thermal) {
        titlePt = thermal58 ? 9.5 : 11.0;
        bodyPt = thermal58 ? 7.2 : 8.2;
        rowHeight = thermal58 ? 20.0 : 24.0;
        logoSize = thermal58 ? 0.0 : 38.0;
    }

    painter.setPen(Qt::NoPen);
    painter.setBrush(sage);
    painter.drawRect(QRectF(left, y, width, thermal58 ? 3.0 : 5.0));
    y += thermal58 ? 7.0 : 12.0;

    if (!thermal58) {
        QString logoPath = Utils::PathUtils::resolvePath(settings_.shopLogoPath, appRoot_);
        if (logoPath.isEmpty() || !QFile::exists(logoPath)) {
            logoPath = Utils::PathUtils::resolvePath(QStringLiteral("assets/logo.png"), appRoot_);
        }
        if (!logoPath.isEmpty() && QFile::exists(logoPath)) {
            QImage logo(logoPath);
            if (!logo.isNull()) {
                logo = logo.scaled(static_cast<int>(logoSize), static_cast<int>(logoSize),
                                   Qt::KeepAspectRatio, Qt::SmoothTransformation);
                painter.drawImage(QPointF(right - logoSize - 4.0, y), logo);
            }
        }
    }

    painter.setPen(dark);
    painter.setFont(QFont(QStringLiteral("Cairo"), titlePt, QFont::Bold));
    painter.drawText(QRectF(left + (thermal58 ? 2.0 : 82.0), y, width - (thermal58 ? 4.0 : 86.0), thermal58 ? 24.0 : 34.0),
                     Qt::AlignRight | Qt::AlignVCenter, settings_.shopName);
    y += thermal58 ? 22.0 : 38.0;

    painter.setFont(QFont(QStringLiteral("Cairo"), thermal58 ? 7.0 : bodyPt - 1.5, QFont::Normal));
    painter.setPen(muted);
    painter.drawText(QRectF(left, y, width, thermal58 ? 28.0 : 24.0),
                     Qt::AlignRight | Qt::TextWordWrap,
                     settings_.shopAddress + QStringLiteral("  |  هاتف: ") + settings_.shopPhone
                         + (settings_.shopEmail.isEmpty() ? QString() : QStringLiteral("  |  ") + settings_.shopEmail));
    y += thermal58 ? 27.0 : 28.0;

    painter.setPen(sage);
    painter.drawLine(QPointF(left, y), QPointF(right, y));
    y += thermal58 ? 6.0 : 10.0;

    painter.setFont(QFont(QStringLiteral("Cairo"), bodyPt - 1.0, QFont::DemiBold));
    painter.setPen(dark);
    const double metaGap = thermal58 ? 3.0 : 6.0;
    const double metaH = thermal58 ? 62.0 : 68.0;
    painter.setBrush(pale);
    painter.setPen(border);
    painter.drawRect(QRectF(left, y, width, metaH));
    painter.setPen(dark);
    painter.drawText(QRectF(right - width * 0.48, y + 7.0, width * 0.46 - metaGap, metaH - 14.0),
                     Qt::AlignRight | Qt::TextWordWrap,
                     QStringLiteral("رقم الفاتورة: ") + sale_.receiptNumber
                         + QStringLiteral("\nالعميل: ") + (sale_.customerName.isEmpty() ? QStringLiteral("عميل نقدي") : sale_.customerName));
    painter.drawText(QRectF(left + 8.0, y + 7.0, width * 0.48 - metaGap, metaH - 14.0),
                     Qt::AlignRight | Qt::TextWordWrap,
                     QStringLiteral("التاريخ: ") + Utils::ArabicUtils::formatDisplayDateTime(sale_.createdAt)
                         + QStringLiteral("\nطريقة الدفع: ") + (sale_.paymentMethod.isEmpty() ? QStringLiteral("نقدي") : sale_.paymentMethod));
    y += metaH + (thermal58 ? 6.0 : 12.0);

    const double tableX = left;
    const double tableW = width;
    const double productW = thermal58 ? tableW * 0.42 : tableW * 0.46;
    const double qtyW = thermal58 ? tableW * 0.13 : tableW * 0.12;
    const double unitW = thermal58 ? tableW * 0.22 : tableW * 0.21;
    const double totalW = tableW - productW - qtyW - unitW;
    const double headerH = thermal58 ? 21.0 : (thermal ? 24.0 : 36.0);

    painter.setPen(Qt::NoPen);
    painter.setBrush(sage);
    painter.drawRect(QRectF(tableX, y, tableW, headerH));
    painter.setPen(white);
    painter.setFont(QFont(QStringLiteral("Cairo"), thermal58 ? 7.0 : bodyPt - 1.0, QFont::Bold));
    painter.drawText(QRectF(tableX, y, totalW, headerH), Qt::AlignCenter, QStringLiteral("الإجمالي"));
    painter.drawText(QRectF(tableX + totalW, y, unitW, headerH), Qt::AlignCenter, QStringLiteral("سعر الوحدة"));
    painter.drawText(QRectF(tableX + totalW + unitW, y, qtyW, headerH), Qt::AlignCenter, QStringLiteral("الكمية"));
    painter.drawText(QRectF(tableX + totalW + unitW + qtyW, y, productW, headerH),
                     Qt::AlignRight | Qt::AlignVCenter, QStringLiteral("المنتج"));
    y += headerH;

    const int rowsPerPage = std::max(1, static_cast<int>((pageRect.height() - y - (pageIndex + 1 == pageCount ? (thermal58 ? 130.0 : 150.0) : 30.0)) / rowHeight));
    const int first = pageIndex * rowsPerPage;
    const int last = std::min(static_cast<int>(sale_.items.size()), first + rowsPerPage);
    painter.setFont(QFont(QStringLiteral("Cairo"), thermal58 ? 7.0 : bodyPt - 0.5, QFont::Medium));
    for (int i = first; i < last; ++i) {
        const auto& item = sale_.items.at(i);
        painter.setPen(border);
        painter.setBrush((i - first) % 2 == 0 ? white : pale);
        painter.drawRect(QRectF(tableX, y, tableW, rowHeight));
        painter.setPen(dark);
        painter.drawText(QRectF(tableX + 4.0, y, totalW - 8.0, rowHeight),
                         Qt::AlignLeft | Qt::AlignVCenter,
                         Utils::ArabicUtils::formatCurrency(item.totalPrice, settings_.currency));
        painter.drawText(QRectF(tableX + totalW + 4.0, y, unitW - 8.0, rowHeight),
                         Qt::AlignLeft | Qt::AlignVCenter,
                         Utils::ArabicUtils::formatCurrency(item.unitPrice, settings_.currency));
        painter.drawText(QRectF(tableX + totalW + unitW, y, qtyW, rowHeight),
                         Qt::AlignCenter, QString::number(item.quantity));
        painter.drawText(QRectF(tableX + totalW + unitW + qtyW + 4.0, y, productW - 8.0, rowHeight),
                         Qt::AlignRight | Qt::AlignVCenter | Qt::TextSingleLine,
                         item.productName);
        y += rowHeight;
    }

    if (pageIndex + 1 == pageCount) {
        y += thermal58 ? 5.0 : 10.0;
        const double summaryW = thermal58 ? width : width * 0.52;
        const double summaryX = left;
        painter.setPen(border);
        painter.setBrush(pale);
        painter.drawRect(QRectF(summaryX, y, summaryW, thermal58 ? 48.0 : 72.0));
        painter.setPen(dark);
        painter.setFont(QFont(QStringLiteral("Cairo"), thermal58 ? 7.2 : bodyPt, QFont::DemiBold));
        double sy = y + (thermal58 ? 4.0 : 7.0);
        painter.drawText(QRectF(summaryX + 8.0, sy, summaryW - 16.0, thermal58 ? 14.0 : 18.0),
                         Qt::AlignRight | Qt::AlignVCenter, QStringLiteral("المجموع الفرعي"));
        painter.drawText(QRectF(summaryX + 8.0, sy, summaryW - 16.0, thermal58 ? 14.0 : 18.0),
                         Qt::AlignLeft | Qt::AlignVCenter,
                         Utils::ArabicUtils::formatCurrency(sale_.subtotal, settings_.currency));
        sy += thermal58 ? 14.0 : 20.0;
        if (sale_.discount > 0.001) {
            painter.setPen(QColor("#8A4D58"));
            painter.drawText(QRectF(summaryX + 8.0, sy, summaryW - 16.0, thermal58 ? 14.0 : 18.0),
                             Qt::AlignRight | Qt::AlignVCenter, QStringLiteral("الخصم"));
            painter.drawText(QRectF(summaryX + 8.0, sy, summaryW - 16.0, thermal58 ? 14.0 : 18.0),
                             Qt::AlignLeft | Qt::AlignVCenter,
                             QStringLiteral("- ") + Utils::ArabicUtils::formatCurrency(sale_.discount, settings_.currency));
            sy += thermal58 ? 14.0 : 20.0;
        }

        painter.setPen(Qt::NoPen);
        painter.setBrush(sage);
        painter.drawRect(QRectF(summaryX, sy, summaryW, thermal58 ? 20.0 : 30.0));
        painter.setPen(white);
        painter.setFont(QFont(QStringLiteral("Cairo"), thermal58 ? 8.0 : bodyPt + 2.0, QFont::Bold));
        painter.drawText(QRectF(summaryX + 8.0, sy, summaryW - 16.0, thermal58 ? 20.0 : 30.0),
                         Qt::AlignRight | Qt::AlignVCenter, QStringLiteral("الإجمالي النهائي"));
        painter.drawText(QRectF(summaryX + 8.0, sy, summaryW - 16.0, thermal58 ? 20.0 : 30.0),
                         Qt::AlignLeft | Qt::AlignVCenter,
                         Utils::ArabicUtils::formatCurrency(sale_.totalAmount, settings_.currency));

        y = sy + (thermal58 ? 26.0 : 38.0);
        if (!sale_.notes.trimmed().isEmpty()) {
            painter.setPen(border);
            painter.setBrush(pale);
            painter.drawRect(QRectF(right - (thermal58 ? width : width * 0.44), y,
                                     thermal58 ? width : width * 0.44,
                                     thermal58 ? 42.0 : 54.0));
            painter.setPen(dark);
            painter.setFont(QFont(QStringLiteral("Cairo"), thermal58 ? 7.0 : bodyPt - 1.0, QFont::Normal));
            painter.drawText(QRectF(right - (thermal58 ? width : width * 0.44) + 6.0, y + 5.0,
                                     (thermal58 ? width : width * 0.44) - 12.0,
                                     thermal58 ? 32.0 : 44.0),
                             Qt::AlignRight | Qt::TextWordWrap,
                             QStringLiteral("ملاحظات:\n") + sale_.notes);
            y += thermal58 ? 46.0 : 58.0;
        }

        painter.setPen(sage);
        painter.drawLine(QPointF(left, y), QPointF(right, y));
        painter.setPen(muted);
        painter.setFont(QFont(QStringLiteral("Cairo"), thermal58 ? 7.0 : bodyPt - 1.0, QFont::Bold));
        painter.drawText(QRectF(left, y + 5.0, width, thermal58 ? 18.0 : 24.0),
                         Qt::AlignHCenter | Qt::AlignVCenter,
                         settings_.footerMessage.isEmpty()
                             ? QStringLiteral("شكراً لتعاملكم معنا")
                             : settings_.footerMessage);
    } else {
        painter.setPen(muted);
        painter.setFont(QFont(QStringLiteral("Cairo"), thermal58 ? 7.0 : bodyPt - 1.5));
        painter.drawText(QRectF(left, pageRect.bottom() - 24.0, width, 18.0),
                         Qt::AlignHCenter,
                         QStringLiteral("تابع — الصفحة %1 من %2").arg(pageIndex + 1).arg(pageCount));
    }

    painter.restore();
}

} // namespace FlowerShop::UI
