#include "ui/FlowLayout.hpp"

#include <QWidget>
#include <QList>
#include <algorithm>

namespace FlowerShop::UI {

FlowLayout::FlowLayout(QWidget* parent, int margin, int hSpacing, int vSpacing)
    : QLayout(parent), hSpace_(hSpacing), vSpace_(vSpacing) {
    setContentsMargins(margin, margin, margin, margin);
}

FlowLayout::~FlowLayout() {
    QLayoutItem* item = nullptr;
    while ((item = takeAt(0)) != nullptr) {
        delete item;
    }
}

void FlowLayout::addItem(QLayoutItem* item) {
    itemList_.append(item);
}

int FlowLayout::horizontalSpacing() const {
    if (hSpace_ >= 0) {
        return hSpace_;
    }
    return smartSpacing(QStyle::PM_LayoutHorizontalSpacing);
}

int FlowLayout::verticalSpacing() const {
    if (vSpace_ >= 0) {
        return vSpace_;
    }
    return smartSpacing(QStyle::PM_LayoutVerticalSpacing);
}

int FlowLayout::count() const {
    return static_cast<int>(itemList_.size());
}

QLayoutItem* FlowLayout::itemAt(int index) const {
    return itemList_.value(index);
}

QLayoutItem* FlowLayout::takeAt(int index) {
    if (index >= 0 && index < itemList_.size()) {
        return itemList_.takeAt(index);
    }
    return nullptr;
}

Qt::Orientations FlowLayout::expandingDirections() const {
    return {};
}

bool FlowLayout::hasHeightForWidth() const {
    return true;
}

int FlowLayout::heightForWidth(int width) const {
    return doLayout(QRect(0, 0, width, 0), true);
}

void FlowLayout::setGeometry(const QRect& rect) {
    QLayout::setGeometry(rect);
    doLayout(rect, false);
}

QSize FlowLayout::sizeHint() const {
    return minimumSize();
}

QSize FlowLayout::minimumSize() const {
    QSize size;
    for (const QLayoutItem* item : itemList_) {
        size = size.expandedTo(item->minimumSize());
    }
    const QMargins margins = contentsMargins();
    size += QSize(margins.left() + margins.right(), margins.top() + margins.bottom());
    return size;
}

int FlowLayout::doLayout(const QRect& rect, bool testOnly) const {
    int left = 0;
    int top = 0;
    int right = 0;
    int bottom = 0;
    getContentsMargins(&left, &top, &right, &bottom);
    const QRect effectiveRect = rect.adjusted(+left, +top, -right, -bottom);

    const bool rtl = parentWidget() ? (parentWidget()->layoutDirection() == Qt::RightToLeft) : true;
    const int spaceX = qMax(0, horizontalSpacing());
    const int spaceY = qMax(0, verticalSpacing());

    int y = effectiveRect.top();
    int totalHeight = 0;
    QList<QLayoutItem*> row;
    int rowNaturalWidth = 0;
    int rowHeight = 0;

    auto placeRow = [&]() {
        if (row.isEmpty()) {
            return;
        }

        int expandingCount = 0;
        for (QLayoutItem* item : row) {
            if (QWidget* widget = item->widget()) {
                const auto policy = widget->sizePolicy().horizontalPolicy();
                if (policy == QSizePolicy::Expanding || policy == QSizePolicy::MinimumExpanding) {
                    ++expandingCount;
                }
            }
        }

        const int gaps = spaceX * qMax(0, row.size() - 1);
        const int extra = qMax(0, effectiveRect.width() - rowNaturalWidth - gaps);
        const int eachExtra = expandingCount > 0 ? extra / expandingCount : 0;
        int remainder = expandingCount > 0 ? extra % expandingCount : 0;

        int x = rtl ? effectiveRect.right() : effectiveRect.left();
        for (QLayoutItem* item : row) {
            QSize itemSize = item->sizeHint();
            bool expanding = false;
            if (QWidget* widget = item->widget()) {
                const auto policy = widget->sizePolicy().horizontalPolicy();
                expanding = policy == QSizePolicy::Expanding || policy == QSizePolicy::MinimumExpanding;
            }
            if (expanding) {
                itemSize.setWidth(itemSize.width() + eachExtra + (remainder > 0 ? 1 : 0));
                if (remainder > 0) {
                    --remainder;
                }
            }

            if (!testOnly) {
                if (rtl) {
                    item->setGeometry(QRect(x - itemSize.width() + 1, y, itemSize.width(), itemSize.height()));
                    x -= itemSize.width() + spaceX;
                } else {
                    item->setGeometry(QRect(x, y, itemSize.width(), itemSize.height()));
                    x += itemSize.width() + spaceX;
                }
            } else {
                x += rtl ? -(itemSize.width() + spaceX) : (itemSize.width() + spaceX);
            }
        }

        y += rowHeight + spaceY;
        totalHeight += rowHeight + spaceY;
        row.clear();
        rowNaturalWidth = 0;
        rowHeight = 0;
    };

    for (QLayoutItem* item : itemList_) {
        const QSize itemSize = item->sizeHint();
        const int candidateWidth = rowNaturalWidth + (row.isEmpty() ? 0 : spaceX) + itemSize.width();
        if (!row.isEmpty() && candidateWidth > effectiveRect.width()) {
            placeRow();
        }

        row.append(item);
        rowNaturalWidth += itemSize.width();
        rowHeight = qMax(rowHeight, itemSize.height());
    }

    placeRow();
    if (totalHeight > 0) {
        totalHeight -= spaceY;
    }
    return totalHeight + top + bottom;
}

int FlowLayout::smartSpacing(QStyle::PixelMetric pm) const {
    QObject* parent = this->parent();
    if (!parent) {
        return -1;
    }
    if (parent->isWidgetType()) {
        auto* pw = static_cast<QWidget*>(parent);
        return pw->style()->pixelMetric(pm, nullptr, pw);
    }
    return static_cast<QLayout*>(parent)->spacing();
}

} // namespace FlowerShop::UI
