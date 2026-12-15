#pragma once

#include "services/ShopManager.hpp"
#include "ui/CustomersPage.hpp"
#include "ui/DashboardPage.hpp"
#include "ui/IconFactory.hpp"
#include "ui/InventoryPage.hpp"
#include "ui/PosPage.hpp"
#include "ui/ProductsPage.hpp"
#include "ui/ReportsPage.hpp"
#include "ui/SalesHistoryPage.hpp"
#include "ui/SettingsPage.hpp"

#include <QButtonGroup>
#include <QLabel>
#include <QLineEdit>
#include <QList>
#include <QMainWindow>
#include <QPushButton>
#include <QStackedWidget>

namespace FlowerShop::UI {

/**
 * @brief النافذة الرئيسية للتطبيق: الشريط الجانبي الأبيض الأنيق، الترويسة، التنقل السلس، والإشعارات
 */
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(Services::ShopManager& manager,
                        QWidget* parent = nullptr);

    void navigateTo(int index);

private slots:
    void onUndoClicked();
    void onQueueClicked();
    void onDataStructuresClicked();
    void onHeaderSearchSubmitted();
    void updateHeaderIndicators();
    void updateBranding();
    void updateClock();
private:
    void refreshNavIcons(int activeIndex);

    Services::ShopManager& manager_;

    QLabel* brandLogoLbl_ = nullptr;
    QLabel* brandTitleLbl_ = nullptr;
    QLabel* brandSubLbl_ = nullptr;
    QLabel* breadcrumbLbl_ = nullptr;
    QLabel* pageTitleLbl_ = nullptr;
    QLabel* pageSubtitleLbl_ = nullptr;
    QLineEdit* headerSearchEdit_ = nullptr;
    QPushButton* alertBtn_ = nullptr;
    QPushButton* undoBtn_ = nullptr;
    QPushButton* queueBtn_ = nullptr;
    QLabel* profileLogoLbl_ = nullptr;
    QLabel* profileNameLbl_ = nullptr;
    QLabel* clockLbl_ = nullptr;

    QButtonGroup* navGroup_ = nullptr;
    QStackedWidget* stack_ = nullptr;

    DashboardPage* dashboardPage_ = nullptr;
    ProductsPage* productsPage_ = nullptr;
    PosPage* posPage_ = nullptr;
    InventoryPage* inventoryPage_ = nullptr;
    CustomersPage* customersPage_ = nullptr;
    SalesHistoryPage* salesHistoryPage_ = nullptr;
    ReportsPage* reportsPage_ = nullptr;
    SettingsPage* settingsPage_ = nullptr;

    QList<AppIcon> navIcons_;
    QStringList pageTitles_;
    QStringList pageSubtitles_;
};

} // namespace FlowerShop::UI
