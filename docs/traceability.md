# Traceability-Matrix

Die Matrix verbindet die Anforderungen der hochgeladenen Dokumente mit Implementierung und automatisierten Nachweisen. Testnamen bezeichnet die CTest-Einträge aus `CMakeLists.txt`. Die Einordnungen zu Dokumentenabweichungen und offenen Punkten stehen in [docs/README.md](README.md).

| Anforderung | Umsetzung | Automatisierter Nachweis | Status |
|---|---|---|---|
| FA-101 | `core/timekeeping`, `storage/time_store`, Timer-Widget | `timekeeping_core`, `storage_timekeeping`, `ui_mainwindow` | Implementiert und getestet |
| FA-102 | Manuelle Eingabe und E3 | `timekeeping_core`, `storage_timekeeping`, `ui_dialogs` | Implementiert und getestet |
| FA-103 | Kalenderblock als Zeiterfassung und fixierter Block | `timekeeping_core`, `storage_timekeeping` | Implementiert und getestet |
| FA-104 | Soll-Ist-Berechnung und Tabelle | `timekeeping_core`, `storage_timekeeping`, `ui_mainwindow` | Implementiert und getestet |
| FA-201 | Tag-, Wochen- und Monatsansicht | `planning_schedule`, `ui_mainwindow` | Implementiert und getestet |
| FA-202 | Tägliche, wöchentliche, monatliche und jährliche Serien | `planning_schedule`, `storage_calendar`, `ui_dialogs` | Implementiert und getestet |
| FA-203 | Konfliktprüfung vor Insert, transaktionale Serien | `planning_schedule`, `storage_calendar` | Implementiert und getestet |
| FA-301 | Dauer und Endtermin in `PlanningRequest` und D4 | `planning_engine`, `ui_dialogs` | Implementiert und getestet |
| FA-302 | Rückwärtsrechnung | `planning_engine` | Implementiert und getestet |
| FA-303 | Vorwärtsrechnung | `planning_engine` | Implementiert und getestet |
| FA-304 | Ausschließlich Kandidatenzeiten verwenden | `planning_candidates`, `planning_engine` | Implementiert und getestet |
| FA-305 | Flexible Arbeitszeitfenster und Tagesdauern | `planning_candidates`, `planning_engine` | Implementiert und getestet |
| FA-306 | Nicht zusammenhängende Blöcke | `planning_engine` | Implementiert und getestet |
| FA-307 | Arbeitszeitmodell je Wochentag | `planning_candidates`, `storage_config` | Implementiert und getestet |
| FA-308 | Pufferberechnung mit Viertelstundenrundung | `planning_engine` | Implementiert und getestet |
| FA-309 | Pufferprotokoll mit Zeitstempel | `storage_monitor`, `storage_logging`, `logging_export` | Implementiert und getestet |
| FA-310 | Nullpufferwarnung und D1 | `planning_engine`, `ui_dialogs` | Implementiert und getestet |
| FA-311 | Endterminwarnung, Vorschlag und D2 | `planning_engine`, `ui_dialogs` | Implementiert und getestet; OP-02-Feintuning offen |
| FA-312 | Belegungsvorschau D3 vor Fixierung | `ui_dialogs`, `ui_mainwindow` | Implementiert und getestet |
| FA-401 | Statusmodell aus dem Pflichtenheft | `core_lifecycle`, `storage_projects` | Implementiert und getestet |
| FA-402 | Abschluss ohne Löschung der Blöcke | `storage_projects` | Implementiert und getestet |
| FA-403 | Vorzeitiges Beenden mit Restzeitfreigabe | `core_lifecycle`, `storage_projects` | Implementiert und getestet |
| FA-404 | Abbruch mit Restzeitfreigabe und erhaltenen Ist-Zeiten | `core_lifecycle`, `storage_projects` | Implementiert und getestet |
| FA-501 | Überwachung zu E1–E5 und abgelaufenen Blöcken | `monitor_delay`, `storage_monitor` | Implementiert und getestet |
| FA-502 | Ereignisgesteuerte Neuberechnung aktiver Restzeiten | `storage_monitor` | Implementiert und getestet |
| FA-503 | Zwei-Stunden-Schwelle oder Folgetag | `monitor_delay`, `storage_monitor` | Implementiert und getestet |
| FA-504 | Freie Zeiten aus Arbeitszeit minus Belegung | `planning_candidates`, `planning_engine` | Implementiert und getestet |
| FA-505 | Abwesenheiten in Kandidatenzeit und Konfliktprüfung | `planning_candidates`, `planning_schedule`, `storage_calendar` | Implementiert und getestet |
| FA-601 | ICS nach RFC 5545 mit stabiler UID | `ics_export`, `storage_calendar` | Implementiert und getestet |
| NF-101 | Puffer-/Ereignisprotokolle, Ansichten und Textexport | `storage_monitor`, `storage_projects`, `storage_logging`, `logging_export` | Implementiert und getestet |
| NF-102 | Lokale INI-Konfiguration und Einzelplatzdatenhaltung | `storage_config` | Implementiert und getestet |
| NF-103 | Bedienbarkeit bei größeren Datenmengen | Keine belastbare Messung ohne quantitative Grenzwerte aus OF-05 | Offen; keine Abnahme behauptet |
| NF-104 | Windows-Ziel, versionierte Ninja-Presets, geprüfte Build-Pfade, CMake-Installation und QtIFW-Paketierung | `packaging_config`, `cmake_connector`, `smoke`, CI mit `tools/build.ps1` und `ninja-debug`, CMake-Installationslauf | Teilweise; frischer Windows-/Setup-Test und MariaDB-Serverkonzept offen |

## Gesamtnachweis

- 20 CTest-Einträge einschließlich Kern-, MariaDB-Integrations-, UI-, Connector-Erkennungs- und Paketdefinitionstests.
- Realer Offscreen-Programmstart mit lokaler MariaDB und temporärer Konfiguration außerhalb des Repositories.
- CMake-Installation in einen separaten Staging-Bereich mit Anwendungsbinary, Beispiel-INI und Schema.
- Kein Login, keine Google-API und keine Netzwerkverbindung außer zur konfigurierten MariaDB-Instanz.
