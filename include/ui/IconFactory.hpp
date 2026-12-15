#pragma once

#include <QColor>
#include <QIcon>
#include <QPixmap>

namespace FlowerShop::UI {

enum class AppIcon {
    Dashboard,
    Products,
    Pos,
    Inventory,
    Customers,
    SalesHistory,
    Reports,
    Settings,
    Undo,
    Queue,
    Plus,
    Minus,
    Edit,
    Trash,
    Search,
    Image,
    Receipt,
    Export,
    Backup,
    Restore,
    Alert,
    Check,
    Flower,
    DataStructure,
    Grid,
    List,
    Bell,
    TrendUp,
    Currency,
    User,
    Cart
};

/**
 * @brief مولّد أيقونات متجهية عالية الدقة عبر QPainter
 * Generates crisp HiDPI vector icons without external SVG plugin dependencies.
 */
class IconFactory {
public:
    static QIcon icon(AppIcon id, const QColor& color = QColor(QStringLiteral("#343B35")), int size = 20);
    static QPixmap pixmap(AppIcon id, const QColor& color = QColor(QStringLiteral("#343B35")), int size = 20);
};

} // namespace FlowerShop::UI
