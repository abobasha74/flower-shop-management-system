# Flower Shop Management System

An Arabic-first desktop point-of-sale and store-management application for flower shops, built with C++17, Qt 6, and SQLite.

[العربية](README.ar.md)

![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white)
![Qt 6](https://img.shields.io/badge/Qt-6-41CD52?logo=qt&logoColor=white)
![SQLite](https://img.shields.io/badge/SQLite-3-003B57?logo=sqlite&logoColor=white)
![Windows](https://img.shields.io/badge/Windows-desktop-0078D4?logo=windows&logoColor=white)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

![Flower Shop dashboard](docs/screenshots/01-dashboard.png)

## Features

- Arabic right-to-left interface, with bundled Arabic fonts and a green floral visual theme.
- Product catalog with card and table views, product images, search, filters, and sorting.
- Point of sale with stock checks, discounts, held orders, and receipt preview, PDF export, and printing.
- Inventory adjustments and movement history, customer records, sales history, and CSV reports.
- Dashboard statistics, sales charts, low-stock indicators, and top-product reports.
- Store settings and SQLite database backup and restore.

## Screenshots

| Dashboard | Products | Point of sale |
|---|---|---|
| <img src="docs/screenshots/01-dashboard.png" alt="Dashboard" width="320"> | <img src="docs/screenshots/02-products.png" alt="Products" width="320"> | <img src="docs/screenshots/03-pos.png" alt="Point of sale" width="320"> |

| Inventory | Customers | Sales history |
|---|---|---|
| <img src="docs/screenshots/04-inventory.png" alt="Inventory" width="320"> | <img src="docs/screenshots/05-customers.png" alt="Customers" width="320"> | <img src="docs/screenshots/06-sales-history.png" alt="Sales history" width="320"> |

| Reports | Settings | Invoice |
|---|---|---|
| <img src="docs/screenshots/07-reports.png" alt="Reports" width="320"> | <img src="docs/screenshots/08-settings.png" alt="Settings" width="320"> | <img src="docs/screenshots/09-invoice.png" alt="Invoice" width="320"> |

## Technology

- C++17 and Qt 6 Widgets
- SQLite through Qt SQL
- CMake and Qt Test
- Windows desktop build with Visual Studio 2022 and MSVC x64

## Custom data structures

The application uses its own structures in core product and point-of-sale workflows, alongside Qt containers.

| Structure or algorithm | Where it is used |
|---|---|
| `SinglyLinkedList<Product>` | In-memory product catalog managed by `ShopManager` |
| `Queue<PendingOrder>` | Held point-of-sale orders, processed in FIFO order |
| `Stack<UndoAction>` | Undo history for supported product and stock changes |
| `BinarySearchTree<int, Product>` | In-memory product index keyed by product ID |
| `QuickSort`, `MergeSort`, `InsertionSort` | Product sorting by popularity, price, name, stock, or ID |
| Linear and binary search | Product filtering (including normalized Arabic text) and ID lookup |

## Project structure

```text
include/
  ds/          Custom data structures and algorithms
  models/      Product, customer, sale, settings, and other data models
  services/    ShopManager business services
  storage/     SQLite database access
  ui/          Qt widgets and pages
  utils/       Arabic text and application-path helpers
src/           C++ implementations and application entry point
ui/            Qt Designer forms
resources/     Qt resources, styles, icons, and bundled fonts
assets/        Product and shop images
tests/         Qt Test suite
scripts/       Windows build helpers and screenshot optimization
docs/
  screenshots/ Application screenshots generated with demo data
  AUDIT_REPORT_AR.md
```

## Build and run on Windows

Install Visual Studio 2022 with the Desktop development with C++ workload, CMake 3.21 or newer, and Qt 6.8.x for `msvc2022_64`.

From PowerShell at the repository root, set `QT6_DIR` to your Qt installation and build:

```powershell
$env:QT6_DIR = 'C:\Qt\6.8.3\msvc2022_64'
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DCMAKE_PREFIX_PATH="$env:QT6_DIR"
cmake --build build --config Release --parallel
& "$env:QT6_DIR\bin\windeployqt.exe" --release --no-translations .\build\Release\FlowerShopSystem.exe
```

Run the application:

```powershell
.\build\Release\FlowerShopSystem.exe
```

Alternatively, `scripts\build_and_run.bat` locates Qt under `C:\Qt` or uses the `QT6_DIR` environment variable, builds Release, deploys Qt runtime files, and starts the application.

## Running tests

Build first, then run the Qt Test suite with the offscreen platform:

```powershell
$env:QT_QPA_PLATFORM = 'offscreen'
ctest --test-dir build -C Release --output-on-failure
```

## Regenerating screenshots

The screenshot mode uses an isolated temporary database populated with demonstration data. It does not use or overwrite the normal application database. Build Release first, then run:

```powershell
.\build\Release\FlowerShopSystem.exe --screenshots docs\screenshots
```

To keep generated PNGs below 500 KiB, install Python 3 and Pillow if needed, then optimize them:

```powershell
python -m pip install Pillow
python scripts\optimize_screenshots.py
```

## Download

Check [GitHub Releases](https://github.com/abobasha74/flower-shop-management-system/releases) for Windows builds. A downloadable release will appear there when one is published.

## Roadmap

- User sign-in and permission management.
- Review how the stored tax setting should affect sale totals before implementing tax calculations.
- Further visual verification of invoice printing on physical printers.

These are planned items, not claims about existing functionality. See the [Arabic audit report](docs/AUDIT_REPORT_AR.md) for known limitations and verification notes.

## License

This project is licensed under the MIT License. See [LICENSE](LICENSE) for the full text.

Copyright (c) 2026 PUT YOUR NAME HERE.

## Credits

The application bundles the Cairo and Tajawal font families for Arabic text. See `resources/fonts/OFL.txt` for the included SIL Open Font License text.
