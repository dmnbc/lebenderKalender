# Windows-Build mit CMake, Ninja und Qt Creator

Diese Anleitung gilt für die bestehende Version mit **MariaDB Connector/C**. QMYSQL ist nicht Bestandteil dieses Builds.

Die Presets in `CMakePresets.json` verwenden fest die Generatoren und Buildverzeichnisse:

| Preset | Buildverzeichnis | Zweck |
|---|---|---|
| `ninja-debug` | `build/ninja-debug` | Entwicklung und Tests |
| `ninja-release` | `build/ninja-release` | Release und Windows-Installer |

Dadurch werden ein versehentlich gewechselter Generator und vermischte Buildverzeichnisse vermieden.

## 1. Voraussetzungen

- Windows 10/11, 64 Bit
- Windows PowerShell 5.1 oder PowerShell 7
- Qt 6 für MinGW 64 Bit einschließlich Qt Widgets und Qt Test
- CMake 3.21 oder neuer
- Ninja
- MariaDB Connector/C passend zur 64-Bit-Zielarchitektur, mit Headern, Import-Bibliothek und Runtime-DLL
- Für die Integrationstests ein erreichbarer MariaDB-Server, beispielsweise XAMPP

XAMPP stellt den Datenbankserver bereit, aber nicht zwingend das Connector/C-SDK. `pkg-config` wird unter Windows nicht benötigt.

## 2. Empfohlener Build mit `tools/build.ps1`

PowerShell im Repository-Verzeichnis öffnen und den Build mit den tatsächlichen Installationspfaden starten:

```powershell
Set-Location "F:\Dev\Active\Qt\lebenderKalender_2"

powershell -NoProfile -File .\tools\build.ps1 `
    -QtDir "C:\Qt\6.10.2\mingw_64" `
    -MariaDBConnectorRoot "C:\Program Files\MariaDB\MariaDB Connector C" `
    -Tests
```

Das Skript führt diese Schritte in fester Reihenfolge aus:

1. CMake, Ninja, MinGW-Compiler, `Qt6Config.cmake` und optional das Connector-Verzeichnis prüfen.
2. `ninja-debug` mit explizitem `Qt6_DIR` und `CMAKE_MAKE_PROGRAM` konfigurieren.
3. Erst nach erfolgreicher Konfiguration das Target `lebender-kalender` bauen.
4. Mit `-Tests` anschließend alle Testtargets bauen und das Test-Preset ausführen.

CMake und Ninja werden über den `PATH` oder die üblichen Qt-Installationspfade gefunden. Bei abweichenden Pfaden werden sie explizit übergeben:

```powershell
powershell -NoProfile -File .\tools\build.ps1 `
    -QtDir "C:\Qt\6.10.2\mingw_64" `
    -CMakeExe "C:\Qt\Tools\CMake_64\bin\cmake.exe" `
    -NinjaExe "C:\Qt\Tools\Ninja\ninja.exe" `
    -MariaDBConnectorRoot "C:\Program Files\MariaDB\MariaDB Connector C"
```

Als C++-Compiler wird ein vorhandenes `g++` im `PATH` verwendet. Andernfalls erkennt das Skript genau eine Installation unter `C:\Qt\Tools\mingw*_64`. Sind mehrere MinGW-Versionen installiert, muss `-CompilerDir` auf das `bin`-Verzeichnis des im Qt-Kit ausgewählten Compilers zeigen, beispielsweise `-CompilerDir "C:\Qt\Tools\mingw_IHRE_VERSION_64\bin"`.

Ohne `-Tests` wird nur die Anwendung gebaut. `-Configuration Release` wählt `ninja-release`. Nach einem Wechsel von Qt-Version, Compiler oder Generator entfernt `-Clean` ausschließlich das zugehörige Preset-Buildverzeichnis vor dem neuen Konfigurieren.

Die EXE liegt nach einem Debug-Build unter `build\ninja-debug\lebender-kalender.exe`. Für den Start in Qt Creator ist dasselbe Kit zu verwenden. Ein direkter Start aus PowerShell erfordert zusätzlich die Qt-, MinGW- und Connector-Laufzeit im `PATH` oder eine mit `windeployqt` vorbereitete Deployment-Mappe; der Build allein kopiert nicht alle Qt-Plugins.

Vor dem Start muss die INI-Konfiguration unter `%APPDATA%\LebenderKalender\lebender-kalender.ini` auf den lokalen MariaDB-Server eingestellt sein. Die MariaDB-Integrationstests werden ohne `LK_TEST_DB_USER` übersprungen; für einen vollständigen Testlauf sind die in `README.md` genannten Testvariablen erforderlich.

## 3. Alternative: Presets direkt aufrufen

Die folgenden Werte sind Beispiele und müssen an die tatsächliche Installation angepasst werden.

```powershell
$repo = "F:\Dev\Active\Qt\lebenderKalender_2"
$qt = "C:\Qt\6.10.2\mingw_64"
$cmake = "C:\Qt\Tools\CMake_64\bin\cmake.exe"
$ctest = "C:\Qt\Tools\CMake_64\bin\ctest.exe"
$ninja = "C:\Qt\Tools\Ninja\ninja.exe"
$connector = "C:\Program Files\MariaDB\MariaDB Connector C"

Set-Location $repo

$requiredFiles = @($cmake, $ctest, $ninja, "$qt\lib\cmake\Qt6\Qt6Config.cmake")
foreach ($file in $requiredFiles) {
    if (-not (Test-Path -LiteralPath $file -PathType Leaf)) {
        throw "Erforderliche Datei fehlt: $file"
    }
}
```

Für diese direkte Variante muss außerdem `g++.exe` über den `PATH` gefunden werden. Das zum Qt-Kit passende MinGW-`bin`-Verzeichnis ist dafür vorübergehend vorne an `$env:Path` anzufügen; `tools/build.ps1` übernimmt dies über `-CompilerDir` beziehungsweise die eindeutige Autoerkennung.

Konfigurieren, Anwendung bauen und anschließend alle Tests ausführen:

```powershell
& $cmake --preset ninja-debug `
    "-DCMAKE_PREFIX_PATH=$qt" `
    "-DQt6_DIR=$qt/lib/cmake/Qt6" `
    "-DCMAKE_MAKE_PROGRAM:FILEPATH=$ninja" `
    "-DMariaDBConnector_ROOT:PATH=$connector"
if ($LASTEXITCODE -ne 0) { throw "CMake-Konfiguration fehlgeschlagen" }

& $cmake --build --preset ninja-debug --target lebender-kalender
if ($LASTEXITCODE -ne 0) { throw "Build von lebender-kalender fehlgeschlagen" }

& $cmake --build --preset ninja-debug
if ($LASTEXITCODE -ne 0) { throw "Build fehlgeschlagen" }

& $ctest --preset ninja-debug
if ($LASTEXITCODE -ne 0) { throw "Mindestens ein Test fehlgeschlagen" }
```

Wenn Connector/C automatisch gefunden wird, kann `-DMariaDBConnector_ROOT` entfallen. `CMakeCache.txt` darf nicht manuell bearbeitet werden.

## 4. Qt Creator verwenden

1. Unter **Projects → Build & Run → Build** das tatsächlich installierte Kit **Desktop Qt 6.10.2 MinGW 64-bit** auswählen.
2. Als Buildverzeichnis `build/ninja-debug` beziehungsweise das Verzeichnis des ausgewählten Presets verwenden.
3. Dieselben Pfade unter **Additional CMake options** eintragen:

```text
-DCMAKE_PREFIX_PATH:PATH=C:/Qt/6.10.2/mingw_64
-DQt6_DIR:PATH=C:/Qt/6.10.2/mingw_64/lib/cmake/Qt6
-DCMAKE_MAKE_PROGRAM:FILEPATH=C:/Qt/Tools/Ninja/ninja.exe
-DMariaDBConnector_ROOT:PATH="C:/Program Files/MariaDB/MariaDB Connector C"
```

4. Zuerst **Run CMake** und danach **Build** ausführen. Erst nach einem erfolgreichen Build die Ausführungskonfiguration **lebender-kalender** auswählen.
5. Keine eigene EXE in einer benutzerdefinierten Ausführungskonfiguration eintragen. Diese Meldung erscheint sonst, obwohl die Anwendung noch nicht gebaut wurde.

`qmake.exe` wird für ein CMake-Projekt nicht als Buildwerkzeug aufgerufen. Ein Qt-Creator-Kit mit einem nicht vorhandenen qmake-Pfad muss korrigiert oder neu erkannt werden; der funktionierende Pfad im Beispiel ist `C:\Qt\6.10.2\mingw_64\bin\qmake.exe`.

## 5. Fehlerbild und Ursache

| Meldung | Ursache und Vorgehen |
|---|---|
| `Could NOT find PkgConfig` | Aktuellen `main`-Stand verwenden. Seit PR #2 ist PkgConfig optional; nicht global deaktivieren. |
| `Qt6Config.cmake` nicht gefunden | Datei mit `Test-Path` prüfen und `Qt6_DIR` sowie `CMAKE_PREFIX_PATH` auf dasselbe Qt-Kit setzen. |
| `cmake` wird nicht erkannt | `tools/build.ps1` mit `-CMakeExe` verwenden oder den vollen Pfad zu `cmake.exe` aufrufen. |
| C++-Compiler wird nicht gefunden | `tools/build.ps1` mit `-CompilerDir` und dem MinGW-`bin`-Verzeichnis des ausgewählten Qt-Kits aufrufen. |
| `ninja: error: unknown target 'lebender-kalender'` | Zuvor ist die Konfiguration fehlgeschlagen oder ein falsches Buildverzeichnis wurde verwendet. Ersten CMake-Fehler beheben und mit demselben Preset neu konfigurieren. |
| qmake ist keine ausführbare Datei | Der konfigurierte Pfad existiert nicht oder gehört zu einem anderen Kit. Vorhandene Qt-Version in Qt Creator korrigieren. |
| Ausführbare Datei in der Ausführungskonfiguration fehlt | Zuerst Konfiguration und Build erfolgreich abschließen; danach das Target `lebender-kalender` statt einer manuell eingetragenen EXE verwenden. |
| `detected dubious ownership` | Nur für das tatsächliche Repository eine Ausnahme setzen, beispielsweise `git config --global --add safe.directory "F:/Dev/Active/Qt/lebenderKalender_2"`; nicht `safe.directory=*` verwenden. |
