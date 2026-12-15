#include "ui/SalesChartWidget.hpp"
#include "ui/ThemePalette.hpp"
#include "utils/ArabicUtils.hpp"

#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QToolTip>
#include <algorithm>
#include <cmath>

namespace FlowerShop::UI {

SalesChartWidget::SalesChartWidget(QWidget* parent)
    : QWidget(parent) {
    setMouseTracking(true);
    setMinimumHeight(215);
}

void SalesChartWidget::setData(const QList<Models::DailyMetric>& metrics, const QString& currency) {
    metrics_ = metrics;
    currency_ = currency;
    hoveredIndex_ = -1;
    update();
}

void SalesChartWidget::paintEvent(QPaintEvent* /*event*/) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const QRectF rect = this->rect();
    const qreal padLeft = 20.0;
    const qreal padRight = 70.0; // RTL axis labels on right edge
    const qreal padTop = 26.0;
    const qreal padBottom = 38.0;

    const QRectF plot(padLeft, padTop, std::max(40.0, rect.width() - padLeft - padRight),
                      std::max(40.0, rect.height() - padTop - padBottom));

    barHitRects_.clear();

    if (metrics_.isEmpty()) {
        p.setPen(Theme::color(Theme::DarkSage));
        p.drawText(rect, Qt::AlignCenter, QStringLiteral("لا توجد بيانات مبيعات متاحة للعرض بعد"));
        return;
    }

    double maxVal = 100.0;
    for (const auto& m : metrics_) {
        maxVal = std::max(maxVal, m.revenue);
    }
    const double step = std::pow(10.0, std::floor(std::log10(maxVal)));
    maxVal = std::ceil((maxVal * 1.15) / (step / 2.0)) * (step / 2.0);
    if (maxVal < 100.0) {
        maxVal = 100.0;
    }

    const int gridLines = 4;
    QFont axisFont = font();
    axisFont.setPointSize(9);
    p.setFont(axisFont);

    for (int i = 0; i <= gridLines; ++i) {
        const qreal ratio = static_cast<qreal>(i) / gridLines;
        const qreal y = plot.bottom() - ratio * plot.height();
        p.setPen(QPen(Theme::color(Theme::Borders), 1.0, i == 0 ? Qt::SolidLine : Qt::DashLine));
        p.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));

        const double val = ratio * maxVal;
        p.setPen(Theme::color(Theme::DarkSage));
        const QRectF labelRect(plot.right() + 10.0, y - 10.0, padRight - 14.0, 20.0);
        p.drawText(labelRect, Qt::AlignRight | Qt::AlignVCenter, QString::number(static_cast<long long>(std::round(val))));
    }

    const int n = metrics_.size();
    const qreal slotW = plot.width() / std::max(1, n);
    const qreal barW = std::min(36.0, std::max(14.0, slotW * 0.42));

    QList<QPointF> trendPoints;

    for (int i = 0; i < n; ++i) {
        const auto& m = metrics_.at(i);
        const qreal cx = plot.right() - (i + 0.5) * slotW;
        const qreal h = (maxVal > 0.0) ? (m.revenue / maxVal) * plot.height() : 0.0;
        const qreal barTop = plot.bottom() - std::max(h, m.revenue > 0.0 ? 6.0 : 0.0);

        QRectF barRect(cx - barW / 2.0, barTop, barW, plot.bottom() - barTop);
        barHitRects_.append(QRectF(cx - slotW / 2.0, plot.top(), slotW, plot.height()));

        const bool isHovered = (i == hoveredIndex_);

        if (isHovered) {
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(232, 238, 229, 150));
            p.drawRoundedRect(QRectF(cx - slotW * 0.42, plot.top(), slotW * 0.84, plot.height()), 8, 8);
        }

        if (barRect.height() > 0.5) {
            QPainterPath barPath;
            const qreal r = std::min(7.0, barRect.height() / 2.0);
            barPath.moveTo(barRect.left(), barRect.bottom());
            barPath.lineTo(barRect.left(), barRect.top() + r);
            barPath.quadTo(barRect.left(), barRect.top(), barRect.left() + r, barRect.top());
            barPath.lineTo(barRect.right() - r, barRect.top());
            barPath.quadTo(barRect.right(), barRect.top(), barRect.right(), barRect.top() + r);
            barPath.lineTo(barRect.right(), barRect.bottom());
            barPath.closeSubpath();

            p.setPen(Qt::NoPen);
            p.setBrush(isHovered ? Theme::color(Theme::DarkSage) : Theme::color(Theme::PrimarySage));
            p.drawPath(barPath);
        }

        if (isHovered) {
            const QString pillText = Utils::ArabicUtils::formatCompactCurrency(m.revenue, currency_);
            QFont valFont = font();
            valFont.setPointSize(8);
            valFont.setBold(true);
            p.setFont(valFont);
            const QFontMetrics fm(valFont);
            const qreal pillW = std::max(64.0, fm.horizontalAdvance(pillText) + 16.0);
            const qreal pillY = std::max(2.0, barTop - 25.0);
            const QRectF pillRect(cx - pillW / 2.0, pillY, pillW, 20.0);

            p.setPen(Qt::NoPen);
            p.setBrush(Theme::color(Theme::DarkSage));
            p.drawRoundedRect(pillRect, 6.0, 6.0);

            p.setPen(Qt::white);
            p.drawText(pillRect, Qt::AlignCenter, pillText);
        }

        trendPoints.append(QPointF(cx, barTop));

        p.setFont(axisFont);
        p.setPen(Theme::color(Theme::DarkSage));
        p.drawText(QRectF(cx - slotW / 2.0, plot.bottom() + 6.0, slotW, 24.0), Qt::AlignCenter, m.label);
    }

    // Blush Pink trend curve with Dark Sage nodes
    if (trendPoints.size() >= 2) {
        QPainterPath linePath;
        linePath.moveTo(trendPoints.first());
        for (int i = 1; i < trendPoints.size(); ++i) {
            const QPointF prev = trendPoints.at(i - 1);
            const QPointF curr = trendPoints.at(i);
            const qreal midX = (prev.x() + curr.x()) / 2.0;
            linePath.cubicTo(QPointF(midX, prev.y()), QPointF(midX, curr.y()), curr);
        }
        p.setPen(QPen(Theme::color(Theme::BlushPink), 2.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(Qt::NoBrush);
        p.drawPath(linePath);

        for (int i = 0; i < trendPoints.size(); ++i) {
            p.setPen(QPen(Theme::color(Theme::PureWhite), 2.0));
            p.setBrush(i == hoveredIndex_ ? Theme::color(Theme::BlushPink) : Theme::color(Theme::DarkSage));
            p.drawEllipse(trendPoints.at(i), i == hoveredIndex_ ? 5.0 : 4.0, i == hoveredIndex_ ? 5.0 : 4.0);
        }
    }
}

void SalesChartWidget::mouseMoveEvent(QMouseEvent* event) {
    int nextHovered = -1;
    for (int i = 0; i < barHitRects_.size(); ++i) {
        if (barHitRects_.at(i).contains(event->position())) {
            nextHovered = i;
            break;
        }
    }
    if (nextHovered != hoveredIndex_) {
        hoveredIndex_ = nextHovered;
        update();
    }
    if (hoveredIndex_ >= 0 && hoveredIndex_ < metrics_.size()) {
        const auto& m = metrics_.at(hoveredIndex_);
        const QString tip = QStringLiteral("التاريخ: %1\nالمبيعات: %2\nعدد الطلبات: %3")
                                .arg(Utils::ArabicUtils::formatDisplayDate(m.isoDate))
                                .arg(Utils::ArabicUtils::formatCurrency(m.revenue, currency_))
                                .arg(m.ordersCount);
        QToolTip::showText(event->globalPosition().toPoint(), tip, this);
    } else {
        QToolTip::hideText();
    }
}

void SalesChartWidget::leaveEvent(QEvent* /*event*/) {
    if (hoveredIndex_ != -1) {
        hoveredIndex_ = -1;
        update();
    }
}

} // namespace FlowerShop::UI
