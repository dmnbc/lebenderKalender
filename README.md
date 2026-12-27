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

WP-01 bis WP-10 sind umgesetzt: Das Qt-Widgets-Hauptfenster baut, MariaDB Connector/C ist eingebunden, das Schema wird versioniert angelegt, CRUD für alle Fach-Tabellen ist verfügbar und die QSettings-Konfiguration ist getestet. Planung, Zeiterfassung, Kalender, Konfliktprüfung, Projektlebenszyklus, Verzugsüberwachung und ICS-Export sind durch Kern- und Integrationstests abgedeckt. Das Hauptfenster enthält Projektliste, Tag-/Wochen-/Monatsansicht, Soll-Ist- und Protokollbereiche sowie das Timer-Widget. D1–D6 sind implementiert; die Projektterminierung zeigt Warnungen und die Belegungsvorschau vor dem Fixieren. Alle 16 CTest-Suites und ein realer Offscreen-Programmstart mit MariaDB sind grün.

Für den MariaDB-Integrationstest werden `LK_TEST_DB_USER` und optional `LK_TEST_DB_HOST`, `LK_TEST_DB_PORT`, `LK_TEST_DB_SCHEMA` und `LK_TEST_DB_PASSWORD` aus der Umgebung gelesen. Ohne `LK_TEST_DB_USER` wird nur dieser Integrationstest übersprungen; Zugangsdaten gehören nicht ins Repository.
