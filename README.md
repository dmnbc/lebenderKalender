# Lebender Kalender

Desktop-Anwendung für Windows 10/11 zur Zeiterfassung, Vorausplanung und automatischen Projektterminierung für genau einen Anwender.

Die verbindlichen Anforderungen und die vorgesehene Modulreihenfolge stehen in den Dokumenten unter `docs/`. Die Umsetzung erfolgt in C++20 mit Qt 6 Widgets, MariaDB, CMake und Qt Test.

## Dokumente

- [Lastenheft, Version 2.1](docs/lastenheft-lebender-kalender-version-2-1.pdf)
- [Pflichtenheft, Version 1.0](docs/pflichtenheft-lebender-kalender-version-1-0.pdf)
- [Umsetzungsspezifikat, Version 1.0](docs/umsetzungsspezifikat-lebender-kalender-version-1-0-vibe-code.pdf)
- [Hinweise zu Dokumentenstand und offenen Punkten](docs/README.md)

## Build und Tests

Voraussetzungen sind CMake 3.21 oder neuer, ein C++20-Compiler, Qt 6 Widgets/Test, MariaDB Connector/C und Ninja.

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
```

## Projektstatus

WP-01 ist umgesetzt: Das Qt-Widgets-Hauptfenster baut, der MariaDB Connector/C ist eingebunden und der CTest-Smoke-Test ist grün. Weitere Arbeitspakete folgen in der Reihenfolge des Umsetzungsspezifikats.
