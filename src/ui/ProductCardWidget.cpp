#include "ui/ProductCardWidget.hpp"
#include "ui/IconFactory.hpp"
#include "ui/ThemePalette.hpp"
#include "ui/UiHelpers.hpp"
#include "utils/ArabicUtils.hpp"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QMouseEvent>
#include <QVBoxLayout>

namespace FlowerShop::UI {

ProductCardWidget::ProductCardWidget(const Models::Product& product,
                                     Mode mode,
                                     const QString& appRoot,
                                     const QString& currency,
                                     int lowStockThreshold,
                                     QWidget* parent)
    : QFrame(parent), product_(product), mode_(mode) {
    setProperty("productCard", true);
    setLayoutDirection(Qt::RightToLeft);
    if (mode == Mode::PosCatalog) {
        setMinimumWidth(226);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    } else {
        setFixedWidth(250);
    }
    setMinimumHeight(mode == Mode::PosCatalog ? 310 : 344);

    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(12, 12, 12, 12);
    mainLayout->setSpacing(9);

    const int imgW = mode == Mode::PosCatalog ? 202 : 226;
    const int imgH = mode == Mode::PosCatalog ? 154 : 168;

    auto* imageHolder = new QWidget(this);
    imageHolder->setFixedSize(imgW, imgH);
    auto* imgGrid = new QGridLayout(imageHolder);
    imgGrid->setContentsMargins(0, 0, 0, 0);

    auto* imageLabel = new QLabel(imageHolder);
    imageLabel->setFixedSize(imgW, imgH);
    imageLabel->setPixmap(UiHelpers::loadProductPixmap(product.imagePath, appRoot, imgW, imgH, 12));
    imgGrid->addWidget(imageLabel, 0, 0);

    auto* overlay = new QWidget(imageHolder);
    overlay->setAttribute(Qt::WA_TranslucentBackground);
    auto* ovLay = new QVBoxLayout(overlay);
    ovLay->setContentsMargins(8, 8, 8, 8);
    auto* topOverlayRow = new QHBoxLayout();
    topOverlayRow->setContentsMargins(0, 0, 0, 0);

    auto* stockBadge = new QLabel(overlay);
    stockBadge->setAlignment(Qt::AlignCenter);
    if (!product.available) {
        stockBadge->setProperty("badge", "danger");
        stockBadge->setText(QStringLiteral("متوقف"));
    } else if (product.isOutOfStock()) {
        stockBadge->setProperty("badge", "danger");
        stockBadge->setText(QStringLiteral("نفد المخزون"));
    } else if (product.isLowStock(lowStockThreshold)) {
        stockBadge->setProperty("badge", "warning");
        stockBadge->setText(QStringLiteral("منخفض: %1").arg(product.quantity));
    } else {
        stockBadge->setProperty("badge", "success");
        stockBadge->setText(QStringLiteral("متوفر: %1").arg(product.quantity));
    }

    auto* idBadge = new QLabel(QStringLiteral("#%1").arg(product.id), overlay);
    idBadge->setStyleSheet(QStringLiteral(
        "background-color: rgba(255, 255, 255, 235); color: %1; border-radius: 8px; "
        "padding: 2px 7px; font-size: 10px; font-weight: 700; border: 1px solid %2;")
        .arg(Theme::DarkText, Theme::Borders));

    topOverlayRow->addWidget(stockBadge);
    topOverlayRow->addStretch();
    topOverlayRow->addWidget(idBadge);
    ovLay->addLayout(topOverlayRow);
    ovLay->addStretch();
    imgGrid->addWidget(overlay, 0, 0);

    mainLayout->addWidget(imageHolder, 0, Qt::AlignHCenter);

    // Category pill + sales counter
    auto* catRow = new QHBoxLayout();
    catRow->setContentsMargins(0, 0, 0, 0);
    auto* catBadge = new QLabel(product.category, this);
    catBadge->setProperty("badge", "blush");
    catRow->addWidget(catBadge);
    catRow->addStretch();
    if (product.totalSold > 0) {
        auto* soldLbl = new QLabel(QStringLiteral("مبيع: %1").arg(product.totalSold), this);
        soldLbl->setProperty("muted", true);
        soldLbl->setStyleSheet(QStringLiteral("font-size: 11px; color: %1;").arg(Theme::DarkSage));
        catRow->addWidget(soldLbl);
    }
    mainLayout->addLayout(catRow);

    // Product Name
    auto* nameLbl = new QLabel(product.name, this);
    nameLbl->setWordWrap(true);
    nameLbl->setStyleSheet(QStringLiteral("font-size: 14px; font-weight: 800; color: %1;").arg(Theme::DarkText));
    nameLbl->setMaximumHeight(42);
    mainLayout->addWidget(nameLbl);

    if (mode == Mode::Management && !product.description.trimmed().isEmpty()) {
        auto* descLbl = new QLabel(product.description, this);
        descLbl->setWordWrap(true);
        descLbl->setMaximumHeight(34);
        descLbl->setStyleSheet(QStringLiteral("font-size: 11px; color: %1;").arg(Theme::DarkSage));
        mainLayout->addWidget(descLbl);
    }

    mainLayout->addStretch();

    // Price row
    auto* priceRow = new QHBoxLayout();
    auto* priceLbl = new QLabel(Utils::ArabicUtils::formatCompactCurrency(product.price, currency), this);
    priceLbl->setStyleSheet(QStringLiteral("font-size: 16px; font-weight: 800; color: %1;").arg(Theme::DarkSage));
    priceRow->addWidget(priceLbl);
    priceRow->addStretch();

    if (mode == Mode::Management && product.costPrice.has_value()) {
        auto* costLbl = new QLabel(
            QStringLiteral("التكلفة: %1").arg(Utils::ArabicUtils::formatCompactCurrency(*product.costPrice, currency)),
            this);
        costLbl->setStyleSheet(QStringLiteral("font-size: 11px; color: %1;").arg(Theme::DarkSage));
        priceRow->addWidget(costLbl);
    }
    mainLayout->addLayout(priceRow);

    // Footer Buttons
    if (mode == Mode::PosCatalog) {
        auto* addBtn = new QPushButton(
            product.isEffectivelyAvailable() ? QStringLiteral("إضافة للسلة") : QStringLiteral("غير متاح"),
            this);
        addBtn->setProperty("btnVariant", product.isEffectivelyAvailable() ? "primary" : "");
        addBtn->setEnabled(product.isEffectivelyAvailable());
        addBtn->setIcon(IconFactory::icon(AppIcon::Plus, product.isEffectivelyAvailable() ? Qt::white : QColor(QStringLiteral("#AEB3AC")), 15));
        addBtn->setCursor(product.isEffectivelyAvailable() ? Qt::PointingHandCursor : Qt::ForbiddenCursor);
        connect(addBtn, &QPushButton::clicked, this, [this]() {
            emit addToCartRequested(product_.id);
        });
        mainLayout->addWidget(addBtn);
    } else {
        auto* actionsRow = new QHBoxLayout();
        actionsRow->setSpacing(6);

        auto* editBtn = new QPushButton(QStringLiteral("تعديل"), this);
        editBtn->setProperty("btnVariant", "softSage");
        editBtn->setIcon(IconFactory::icon(AppIcon::Edit, Theme::color(Theme::DarkSage), 14));
        editBtn->setCursor(Qt::PointingHandCursor);
        connect(editBtn, &QPushButton::clicked, this, [this]() {
            emit editRequested(product_.id);
        });

        auto* stockBtn = new QPushButton(QStringLiteral("مخزون"), this);
        stockBtn->setProperty("btnVariant", "softBlush");
        stockBtn->setIcon(IconFactory::icon(AppIcon::Inventory, Theme::color(Theme::DarkBlushText), 14));
        stockBtn->setCursor(Qt::PointingHandCursor);
        stockBtn->setToolTip(QStringLiteral("تحديث كمية المخزون"));
        connect(stockBtn, &QPushButton::clicked, this, [this]() {
            emit stockRequested(product_.id);
        });

        auto* delBtn = new QPushButton(this);
        delBtn->setProperty("btnVariant", "danger");
        delBtn->setProperty("iconOnly", true);
        delBtn->setIcon(IconFactory::icon(AppIcon::Trash, Theme::color(Theme::Danger), 15));
        delBtn->setToolTip(QStringLiteral("حذف المنتج"));
        delBtn->setCursor(Qt::PointingHandCursor);
        connect(delBtn, &QPushButton::clicked, this, [this]() {
            emit deleteRequested(product_.id);
        });

        actionsRow->addWidget(editBtn, 2);
        actionsRow->addWidget(stockBtn, 1);
        actionsRow->addWidget(delBtn, 0);
        mainLayout->addLayout(actionsRow);
    }

    UiHelpers::applyCardShadow(this, 16.0, 3, 18);
}

void ProductCardWidget::mouseDoubleClickEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        if (mode_ == Mode::PosCatalog && product_.isEffectivelyAvailable()) {
            emit addToCartRequested(product_.id);
        } else if (mode_ == Mode::Management) {
            emit editRequested(product_.id);
        }
    }
    QFrame::mouseDoubleClickEvent(event);
}

} // namespace FlowerShop::UI
