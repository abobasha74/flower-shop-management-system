#include "ui/IconFactory.hpp"

#include <QPainter>
#include <QPainterPath>

namespace FlowerShop::UI {

QIcon IconFactory::icon(AppIcon id, const QColor& color, int size) {
    QIcon ic;
    ic.addPixmap(pixmap(id, color, size));
    return ic;
}

QPixmap IconFactory::pixmap(AppIcon id, const QColor& color, int size) {
    const qreal dpr = 2.0;
    QPixmap pm(static_cast<int>(size * dpr), static_cast<int>(size * dpr));
    pm.setDevicePixelRatio(dpr);
    pm.fill(Qt::transparent);

    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.scale(size / 24.0, size / 24.0);

    QPen pen(color, 1.85, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);

    switch (id) {
    case AppIcon::Dashboard: {
        p.drawRoundedRect(3, 3, 8, 8, 2, 2);
        p.drawRoundedRect(13, 3, 8, 5, 2, 2);
        p.drawRoundedRect(13, 11, 8, 10, 2, 2);
        p.drawRoundedRect(3, 14, 8, 7, 2, 2);
        break;
    }
    case AppIcon::Products: {
        p.drawRoundedRect(3, 7, 18, 13, 2.5, 2.5);
        p.drawLine(3, 11, 21, 11);
        p.drawLine(9, 7, 11, 3);
        p.drawLine(15, 7, 13, 3);
        p.drawLine(11, 3, 13, 3);
        break;
    }
    case AppIcon::Pos: {
        p.drawRoundedRect(3, 4, 18, 11, 2, 2);
        p.drawLine(7, 19, 17, 19);
        p.drawLine(12, 15, 12, 19);
        p.drawLine(7, 9, 11, 9);
        p.drawLine(14, 9, 17, 9);
        break;
    }
    case AppIcon::Inventory: {
        p.drawRoundedRect(4, 4, 16, 16, 2, 2);
        p.drawLine(4, 10, 20, 10);
        p.drawLine(10, 4, 10, 20);
        p.drawLine(13, 15, 17, 15);
        break;
    }
    case AppIcon::Customers: {
        p.drawEllipse(7, 4, 6, 6);
        p.drawArc(3, 13, 14, 9, 0, 180 * 16);
        p.drawEllipse(15, 6, 4.5, 4.5);
        p.drawArc(14, 13, 7, 7, 0, 140 * 16);
        break;
    }
    case AppIcon::SalesHistory: {
        p.drawRoundedRect(5, 3, 14, 18, 2, 2);
        p.drawLine(8, 8, 16, 8);
        p.drawLine(8, 12, 16, 12);
        p.drawLine(8, 16, 13, 16);
        break;
    }
    case AppIcon::Reports: {
        p.drawLine(4, 20, 20, 20);
        p.drawRoundedRect(5, 12, 3, 8, 1, 1);
        p.drawRoundedRect(10.5, 7, 3, 13, 1, 1);
        p.drawRoundedRect(16, 4, 3, 16, 1, 1);
        break;
    }
    case AppIcon::Settings: {
        p.drawEllipse(8.5, 8.5, 7, 7);
        for (int i = 0; i < 8; ++i) {
            p.save();
            p.translate(12, 12);
            p.rotate(i * 45);
            p.drawLine(0, -9, 0, -6.5);
            p.restore();
        }
        break;
    }
    case AppIcon::Undo: {
        p.drawArc(5, 8, 14, 11, -30 * 16, 210 * 16);
        p.drawLine(5, 11, 5, 6);
        p.drawLine(5, 11, 10, 11);
        break;
    }
    case AppIcon::Queue: {
        p.drawEllipse(5, 4, 14, 14);
        p.drawLine(12, 7, 12, 11);
        p.drawLine(12, 11, 15, 13);
        p.drawLine(5, 21, 19, 21);
        break;
    }
    case AppIcon::Plus: {
        p.drawLine(12, 5, 12, 19);
        p.drawLine(5, 12, 19, 12);
        break;
    }
    case AppIcon::Minus: {
        p.drawLine(5, 12, 19, 12);
        break;
    }
    case AppIcon::Edit: {
        QPainterPath path;
        path.moveTo(4, 20);
        path.lineTo(5, 15);
        path.lineTo(16, 4);
        path.lineTo(20, 8);
        path.lineTo(9, 19);
        path.closeSubpath();
        p.drawPath(path);
        break;
    }
    case AppIcon::Trash: {
        p.drawLine(4, 6, 20, 6);
        p.drawLine(9, 6, 10, 3);
        p.drawLine(10, 3, 14, 3);
        p.drawLine(14, 3, 15, 6);
        p.drawRoundedRect(6, 6, 12, 15, 2, 2);
        p.drawLine(10, 10, 10, 17);
        p.drawLine(14, 10, 14, 17);
        break;
    }
    case AppIcon::Search: {
        p.drawEllipse(4, 4, 12, 12);
        p.drawLine(14.5, 14.5, 20, 20);
        break;
    }
    case AppIcon::Image: {
        p.drawRoundedRect(3, 4, 18, 16, 2.5, 2.5);
        p.drawEllipse(7, 8, 2.5, 2.5);
        p.drawLine(4, 17, 10, 12);
        p.drawLine(10, 12, 14, 15);
        p.drawLine(14, 15, 17, 13);
        p.drawLine(17, 13, 20, 17);
        break;
    }
    case AppIcon::Receipt: {
        QPainterPath path;
        path.moveTo(5, 3);
        path.lineTo(19, 3);
        path.lineTo(19, 21);
        path.lineTo(16, 19);
        path.lineTo(12, 21);
        path.lineTo(8, 19);
        path.lineTo(5, 21);
        path.closeSubpath();
        p.drawPath(path);
        p.drawLine(8, 8, 16, 8);
        p.drawLine(8, 12, 16, 12);
        p.drawLine(8, 16, 12, 16);
        break;
    }
    case AppIcon::Export:
    case AppIcon::Backup: {
        p.drawLine(12, 4, 12, 15);
        p.drawLine(8, 11, 12, 15);
        p.drawLine(16, 11, 12, 15);
        p.drawLine(4, 16, 4, 20);
        p.drawLine(4, 20, 20, 20);
        p.drawLine(20, 20, 20, 16);
        break;
    }
    case AppIcon::Restore: {
        p.drawLine(12, 15, 12, 4);
        p.drawLine(8, 8, 12, 4);
        p.drawLine(16, 8, 12, 4);
        p.drawLine(4, 16, 4, 20);
        p.drawLine(4, 20, 20, 20);
        p.drawLine(20, 20, 20, 16);
        break;
    }
    case AppIcon::Alert: {
        QPainterPath tri;
        tri.moveTo(12, 3);
        tri.lineTo(21, 19);
        tri.lineTo(3, 19);
        tri.closeSubpath();
        p.drawPath(tri);
        p.drawLine(12, 9, 12, 13.5);
        p.drawPoint(12, 16.5);
        break;
    }
    case AppIcon::Check: {
        p.drawLine(5, 12.5, 10, 17.5);
        p.drawLine(10, 17.5, 19, 7);
        break;
    }
    case AppIcon::Flower: {
        p.drawEllipse(9.5, 9.5, 5, 5);
        p.drawEllipse(9.5, 4, 5, 5);
        p.drawEllipse(9.5, 15, 5, 5);
        p.drawEllipse(4, 9.5, 5, 5);
        p.drawEllipse(15, 9.5, 5, 5);
        break;
    }
    case AppIcon::DataStructure: {
        p.drawEllipse(9.5, 3, 5, 5);
        p.drawEllipse(4, 15, 5, 5);
        p.drawEllipse(15, 15, 5, 5);
        p.drawLine(11, 7.5, 7.5, 15);
        p.drawLine(13, 7.5, 16.5, 15);
        break;
    }
    case AppIcon::Grid: {
        p.drawRoundedRect(4, 4, 6.5, 6.5, 1.5, 1.5);
        p.drawRoundedRect(13.5, 4, 6.5, 6.5, 1.5, 1.5);
        p.drawRoundedRect(4, 13.5, 6.5, 6.5, 1.5, 1.5);
        p.drawRoundedRect(13.5, 13.5, 6.5, 6.5, 1.5, 1.5);
        break;
    }
    case AppIcon::List: {
        p.drawLine(4, 7, 20, 7);
        p.drawLine(4, 12, 20, 12);
        p.drawLine(4, 17, 20, 17);
        break;
    }
    case AppIcon::Bell: {
        QPainterPath bell;
        bell.moveTo(6, 15);
        bell.lineTo(6, 10);
        bell.arcTo(6, 4, 12, 12, 180, -180);
        bell.lineTo(18, 15);
        bell.lineTo(20, 17);
        bell.lineTo(4, 17);
        bell.closeSubpath();
        p.drawPath(bell);
        p.drawArc(10, 17, 4, 3, 180 * 16, 180 * 16);
        break;
    }
    case AppIcon::TrendUp: {
        p.drawLine(4, 17, 9.5, 11.5);
        p.drawLine(9.5, 11.5, 13.5, 14.5);
        p.drawLine(13.5, 14.5, 20, 7);
        p.drawLine(15, 7, 20, 7);
        p.drawLine(20, 7, 20, 12);
        break;
    }
    case AppIcon::Currency: {
        p.drawEllipse(4, 4, 16, 16);
        p.drawLine(12, 8, 12, 16);
        p.drawLine(9, 10, 15, 10);
        p.drawLine(9, 14, 15, 14);
        break;
    }
    case AppIcon::User: {
        p.drawEllipse(8.5, 4, 7, 7);
        p.drawArc(4.5, 13, 15, 9, 0, 180 * 16);
        break;
    }
    case AppIcon::Cart: {
        p.drawLine(3, 5, 6, 5);
        p.drawLine(6, 5, 8.5, 15);
        p.drawLine(8.5, 15, 18.5, 15);
        p.drawLine(18.5, 15, 20.5, 8);
        p.drawLine(7, 8, 20.5, 8);
        p.drawEllipse(8.5, 18, 2.2, 2.2);
        p.drawEllipse(16.5, 18, 2.2, 2.2);
        break;
    }
    }
    return pm;
}

} // namespace FlowerShop::UI
