# Windows-Installer mit Qt Installer Framework

Die Paketierung verwendet Qt Installer Framework und `windeployqt`. Das Skript `packaging/windows/build-installer.ps1` installiert zunächst die CMake-Ziele in einen Staging-Bereich, bündelt die Qt-Laufzeit und die MariaDB-Connector/C-DLL und ruft danach `binarycreator` auf.

## Voraussetzungen

- Windows 10/11, 64 Bit
- Qt 6 für Windows inklusive `windeployqt`
- Qt Installer Framework inklusive `binarycreator`
- MariaDB-Connector/C-SDK mit Headern, Import-Bibliothek und Runtime-DLL
- Ein erreichbarer MariaDB-Server; das Schema wird beim ersten Anwendungsstart angelegt

## Build

Die Pfade werden als CMake-Cache-Variablen übergeben:

```powershell
cmake -S . -B build -A x64 `
  -DMariaDBConnector_ROOT="C:/Program Files/MariaDB/MariaDB Connector C" `
  -DWINDEPLOYQT_EXECUTABLE="C:/Qt/6.x/msvc64_64/bin/windeployqt.exe" `
  -DQTIFW_BINARYCREATOR_EXECUTABLE="C:/Qt/Tools/QtInstallerFramework/x/bin/binarycreator.exe" `
  -DMARIADB_RUNTIME_DLL="C:/Program Files/MariaDB/MariaDB Connector C/bin/libmariadb.dll"
cmake --build build --config Release
cmake --build build --config Release --target windows-installer
```

`MARIADB_RUNTIME_DLL` ist mit der von CMake erkannten DLL vorbelegt und muss nur bei einem abweichenden Pfad erneut gesetzt werden. Das Ergebnis ist `build/LebenderKalender-Setup.exe`.

Vor dem ersten Start ist `config/beispiel.ini` nach `%APPDATA%\LebenderKalender\lebender-kalender.ini` zu kopieren und mit den lokalen Datenbankzugangsdaten zu versehen. Die Beispieldatei enthält kein Kennwort. Ein vorhandenes produktives Config-File wird vom Installer nicht überschrieben.

## Abnahmegrenze

Die Skripte und Paketdefinitionen werden im Repository geprüft. Ein echter Setup-Lauf auf einem frischen Windows-System sowie die Signatur des Installers sind separate Abnahmeshritte. Der MariaDB-Server ist derzeit eine Systemvoraussetzung und nicht Bestandteil des Installers.
