#pragma once

#include "models/Sale.hpp"
#include "models/ShopSettings.hpp"
#include <QDialog>
#include <QTextBrowser>
#include <QRectF>
class QTextDocument;
class QPrinter;
class QPainter;

namespace FlowerShop::UI {

/**
 * @brief نافذة عرض وطباعة الفاتورة العربية الاحترافية (بصيغة PDF أو الطباعة المباشرة)
 */
class ReceiptDialog : public QDialog {
    Q_OBJECT

public:
    explicit ReceiptDialog(const Models::Sale& sale,
                           const Models::ShopSettings& settings,
                           const QString& appRoot,
                           QWidget* parent = nullptr);

    bool exportPdf(const QString& filePath, QString* outError = nullptr);

private slots:
    void onPrint();
    void onSavePdf();

private:
    QString buildReceiptHtml() const;
    QString buildReceiptHtmlLegacy() const;
    QString buildReceiptHtmlLegacyCommercial() const;
    QTextDocument* createReceiptDocument() const;
    void configurePrinter(QPrinter& printer) const;
    void renderReceiptToPainter(QPainter& painter, const QRectF& pageRect,
                                int pageIndex, int pageCount) const;
    int receiptPageCount(const QRectF& pageRect) const;

    Models::Sale sale_;
    Models::ShopSettings settings_;
    QString appRoot_;
    QTextBrowser* viewer_ = nullptr;
};

} // namespace FlowerShop::UI
