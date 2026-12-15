#pragma once

#include "models/DashboardStats.hpp"
#include <QList>
#include <QWidget>

namespace FlowerShop::UI {

/**
 * @brief مكون رسم بياني تفاعلي لعرض المبيعات والأرباح عبر QPainter بتصميم متناسق مع RTL
 * Custom smooth bar/area sales chart matching the boutique rose & sage palette.
 */
class SalesChartWidget : public QWidget {
    Q_OBJECT

public:
    explicit SalesChartWidget(QWidget* parent = nullptr);

    void setData(const QList<Models::DailyMetric>& metrics, const QString& currency);
    QSize sizeHint() const override { return QSize(480, 260); }
    QSize minimumSizeHint() const override { return QSize(280, 210); }

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    QList<Models::DailyMetric> metrics_;
    QString currency_ = QStringLiteral("ج.م");
    int hoveredIndex_ = -1;
    QList<QRectF> barHitRects_;
};

} // namespace FlowerShop::UI
