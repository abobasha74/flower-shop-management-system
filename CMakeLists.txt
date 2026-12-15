cmake_minimum_required(VERSION 3.21)

project(FlowerShopManagementSystem
    VERSION 2.0.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOUIC_SEARCH_PATHS "${CMAKE_CURRENT_SOURCE_DIR}/ui")

# Allow passing -DCMAKE_PREFIX_PATH=C:/Qt/6.x.x/msvc2022_64
find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Sql PrintSupport Test)

if(MSVC)
    add_compile_options(/utf-8 /W4)
endif()

set(CORE_HEADERS
    include/ds/BinarySearchTree.hpp
    include/ds/DynamicArray.hpp
    include/ds/Queue.hpp
    include/ds/SearchingAlgorithms.hpp
    include/ds/SinglyLinkedList.hpp
    include/ds/SortingAlgorithms.hpp
    include/ds/Stack.hpp
    include/models/CartItem.hpp
    include/models/Customer.hpp
    include/models/DashboardStats.hpp
    include/models/InventoryMovement.hpp
    include/models/PendingOrder.hpp
    include/models/Product.hpp
    include/models/Sale.hpp
    include/models/ShopSettings.hpp
    include/models/UndoAction.hpp
    include/services/ShopManager.hpp
    include/storage/DatabaseManager.hpp
    include/utils/ArabicUtils.hpp
    include/utils/PathUtils.hpp
)

set(CORE_SOURCES
    src/services/ShopManager.cpp
    src/storage/DatabaseManager.cpp
)

set(UI_HEADERS
    include/ui/CustomerDialog.hpp
    include/ui/CustomersPage.hpp
    include/ui/DashboardPage.hpp
    include/ui/DataStructuresDialog.hpp
    include/ui/FlowLayout.hpp
    include/ui/IconFactory.hpp
    include/ui/InventoryPage.hpp
    include/ui/MainWindow.hpp
    include/ui/PendingOrdersDialog.hpp
    include/ui/PosPage.hpp
    include/ui/ProductCardWidget.hpp
    include/ui/ProductDialog.hpp
    include/ui/ProductsPage.hpp
    include/ui/ReceiptDialog.hpp
    include/ui/ReportsPage.hpp
    include/ui/SalesChartWidget.hpp
    include/ui/SalesHistoryPage.hpp
    include/ui/SettingsPage.hpp
    include/ui/StatCardWidget.hpp
    include/ui/StockAdjustDialog.hpp
    include/ui/ThemePalette.hpp
    include/ui/ToastWidget.hpp
    include/ui/UiHelpers.hpp
)

set(UI_SOURCES
    src/ui/CustomerDialog.cpp
    src/ui/CustomersPage.cpp
    src/ui/DashboardPage.cpp
    src/ui/DataStructuresDialog.cpp
    src/ui/FlowLayout.cpp
    src/ui/IconFactory.cpp
    src/ui/InventoryPage.cpp
    src/ui/MainWindow.cpp
    src/ui/PendingOrdersDialog.cpp
    src/ui/PosPage.cpp
    src/ui/ProductCardWidget.cpp
    src/ui/ProductDialog.cpp
    src/ui/ProductsPage.cpp
    src/ui/ReceiptDialog.cpp
    src/ui/ReportsPage.cpp
    src/ui/SalesChartWidget.cpp
    src/ui/SalesHistoryPage.cpp
    src/ui/SettingsPage.cpp
    src/ui/StatCardWidget.cpp
    src/ui/StockAdjustDialog.cpp
    src/ui/ToastWidget.cpp
    src/ui/UiHelpers.cpp
)

set(UI_FORMS
    ui/CustomerDialog.ui
    ui/ProductDialog.ui
)

set(RESOURCES
    resources/resources.qrc
)

add_library(FlowerShopCore STATIC
    ${CORE_HEADERS}
    ${CORE_SOURCES}
    ${UI_HEADERS}
    ${UI_SOURCES}
    ${UI_FORMS}
    ${RESOURCES}
)

target_include_directories(FlowerShopCore PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_link_libraries(FlowerShopCore PUBLIC
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Sql
    Qt6::PrintSupport
)

qt_add_executable(FlowerShopSystem
    WIN32
    src/main.cpp
)

target_link_libraries(FlowerShopSystem PRIVATE FlowerShopCore)

set_target_properties(FlowerShopSystem PROPERTIES
    OUTPUT_NAME "FlowerShopSystem"
)

# Copy assets directory beside built executable so standalone runs find sample images
add_custom_command(TARGET FlowerShopSystem POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:FlowerShopSystem>/assets"
    COMMAND ${CMAKE_COMMAND} -E make_directory
        "$<TARGET_FILE_DIR:FlowerShopSystem>/data"
)

# Automated Tests
enable_testing()

qt_add_executable(FlowerShopTests
    tests/test_flower_shop.cpp
)

target_link_libraries(FlowerShopTests PRIVATE
    FlowerShopCore
    Qt6::Test
)

add_test(NAME FlowerShopAutomatedTests COMMAND FlowerShopTests)
