# Contributing

Thanks for your interest in improving the Flower Shop Management System!

## Getting started

1. Fork the repository and create a branch from `main`.
2. Build the project following the **Build & Run** section in [README.md](README.md)
   (Windows, Visual Studio 2022, Qt 6.8.x, CMake 3.21+).
3. Make your change, keeping the existing code style (C++17, Qt 6).
4. Run the automated tests before opening a pull request:

   ```powershell
   $env:QT_QPA_PLATFORM = 'offscreen'
   ctest --test-dir build -C Release --output-on-failure
   ```

5. Open a pull request describing what changed and why.

## Guidelines

- Keep pull requests focused on a single change.
- Add or update tests when you change behavior.
- Never commit real customer data, databases (`*.db`), build output, or secrets.
- UI changes: please attach a screenshot (use fake demo data only).

## Reporting bugs and ideas

Use the issue templates: **Bug report** or **Feature request**.
