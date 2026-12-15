# Contributing

Thanks for helping improve Flower Shop Management System. For larger changes, open an issue first to agree on the scope. Keep pull requests focused and preserve existing sales, inventory, and database behavior unless the change explicitly targets it.

## Development

- Use C++17, Qt 6 Widgets, and the existing CMake project structure.
- Follow the neighboring code's naming, formatting, and error-handling patterns.
- Update the relevant English and Arabic documentation for user-visible changes.
- Do not include real customer databases, credentials, personal machine paths, or generated build/deployment files.

## Build and test

On Windows with Visual Studio 2022 and Qt 6.8.x (`msvc2022_64`), configure and build from PowerShell at the repository root:

```powershell
$env:QT6_DIR = 'C:\Qt\6.8.3\msvc2022_64'
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DCMAKE_PREFIX_PATH="$env:QT6_DIR"
cmake --build build --config Release --parallel
$env:QT_QPA_PLATFORM = 'offscreen'
ctest --test-dir build -C Release --output-on-failure
```

Include the commands and results used to verify a pull request. Never commit generated `build/` or `customer-deployment/` output.
