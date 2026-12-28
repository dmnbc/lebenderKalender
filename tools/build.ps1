[CmdletBinding()]
param(
    [string]$QtDir = "",
    [string]$CMakeExe = "",
    [string]$NinjaExe = "",
    [string]$CompilerDir = "",
    [string]$MariaDBConnectorRoot = "",
    [ValidateSet("Debug", "Release")]
    [string]$Configuration = "Debug",
    [switch]$Tests,
    [switch]$Clean
)

$ErrorActionPreference = "Stop"

function Resolve-Tool {
    param(
        [string]$ExplicitPath,
        [string]$CommandName,
        [string[]]$FallbackPaths
    )

    if (-not [string]::IsNullOrWhiteSpace($ExplicitPath)) {
        $resolved = Resolve-Path -LiteralPath $ExplicitPath -ErrorAction SilentlyContinue
        if ($null -eq $resolved) {
            throw "Werkzeug nicht gefunden: $ExplicitPath"
        }
        return $resolved.Path
    }

    $command = Get-Command $CommandName -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($null -ne $command) {
        return $command.Source
    }

    foreach ($path in $FallbackPaths) {
        if (Test-Path -LiteralPath $path -PathType Leaf) {
            return (Resolve-Path -LiteralPath $path).Path
        }
    }

    throw "$CommandName wurde nicht gefunden. Pfad mit -$($CommandName)Exe angeben."
}

function Invoke-NativeCommand {
    param(
        [string]$FilePath,
        [string[]]$Arguments
    )

    & $FilePath @Arguments
    if ($LASTEXITCODE -ne 0) {
        throw "Befehl mit Exitcode $LASTEXITCODE fehlgeschlagen: $FilePath $($Arguments -join ' ')"
    }
}

$repoRoot = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$windows = [Environment]::OSVersion.Platform -eq [PlatformID]::Win32NT
$preset = if ($Configuration -eq "Debug") { "ninja-debug" } else { "ninja-release" }
$buildDir = Join-Path $repoRoot "build/$preset"

if (-not $QtDir -and $env:QTDIR) {
    $QtDir = $env:QTDIR
}
if ($windows -and [string]::IsNullOrWhiteSpace($QtDir)) {
    throw "QtDir fehlt. Beispiel: -QtDir 'C:\Qt\6.10.2\mingw_64'"
}

$compilerName = if ($windows) { "g++.exe" } else { "g++" }
$compilerCommand = Get-Command $compilerName -CommandType Application -ErrorAction SilentlyContinue |
    Select-Object -First 1
if (-not [string]::IsNullOrWhiteSpace($CompilerDir)) {
    $compilerPath = (Resolve-Path -LiteralPath $CompilerDir -ErrorAction SilentlyContinue).Path
    if (-not $compilerPath -or -not (Test-Path -LiteralPath $compilerPath -PathType Container)) {
        throw "Compiler-Verzeichnis nicht gefunden: $CompilerDir"
    }
    if (-not (Test-Path -LiteralPath (Join-Path $compilerPath $compilerName) -PathType Leaf)) {
        throw "$compilerName fehlt im Compiler-Verzeichnis: $compilerPath"
    }
    $env:Path = "$compilerPath$([IO.Path]::PathSeparator)$env:Path"
}
elseif ($null -eq $compilerCommand -and $windows) {
    $compilerCandidates = @()
    $qtTools = "C:\Qt\Tools"
    if (Test-Path -LiteralPath $qtTools -PathType Container) {
        foreach ($directory in Get-ChildItem -LiteralPath $qtTools -Directory -Filter "mingw*_64") {
            $candidate = Join-Path $directory.FullName "bin"
            if (Test-Path -LiteralPath (Join-Path $candidate $compilerName) -PathType Leaf) {
                $compilerCandidates += $candidate
            }
        }
    }
    if ($compilerCandidates.Count -eq 1) {
        $env:Path = "$($compilerCandidates[0])$([IO.Path]::PathSeparator)$env:Path"
    }
    elseif ($compilerCandidates.Count -gt 1) {
        throw "Mehrere MinGW-Compiler gefunden. -CompilerDir mit dem bin-Verzeichnis des ausgewählten Qt-Kits angeben."
    }
    else {
        throw "MinGW-C++-Compiler nicht gefunden. -CompilerDir mit dem bin-Verzeichnis des ausgewählten Qt-Kits angeben."
    }
}

$cmakeFallbacks = @(
    "C:\Qt\Tools\CMake_64\bin\cmake.exe",
    "C:\Program Files\CMake\bin\cmake.exe"
)
$ninjaFallbacks = @("C:\Qt\Tools\Ninja\ninja.exe")
$cmakePath = Resolve-Tool -ExplicitPath $CMakeExe -CommandName "cmake" -FallbackPaths $cmakeFallbacks
$ninjaPath = Resolve-Tool -ExplicitPath $NinjaExe -CommandName "ninja" -FallbackPaths $ninjaFallbacks

$configureArgs = @(
    "--preset",
    $preset,
    "-DCMAKE_MAKE_PROGRAM:FILEPATH=$ninjaPath"
)

if (-not [string]::IsNullOrWhiteSpace($QtDir)) {
    $qtPath = (Resolve-Path -LiteralPath $QtDir -ErrorAction SilentlyContinue).Path
    if (-not $qtPath) {
        throw "Qt-Verzeichnis nicht gefunden: $QtDir"
    }
    $qt6Dir = Join-Path $qtPath "lib/cmake/Qt6"
    $qt6Config = Join-Path $qt6Dir "Qt6Config.cmake"
    if (-not (Test-Path -LiteralPath $qt6Config -PathType Leaf)) {
        throw "Qt6Config.cmake fehlt: $qt6Config. QtDir muss auf das Compiler-Kit zeigen, nicht auf C:\Qt."
    }
    $configureArgs += "-DCMAKE_PREFIX_PATH:PATH=$qtPath"
    $configureArgs += "-DQt6_DIR:PATH=$qt6Dir"
}

if (-not [string]::IsNullOrWhiteSpace($MariaDBConnectorRoot)) {
    $connectorPath = (Resolve-Path -LiteralPath $MariaDBConnectorRoot -ErrorAction SilentlyContinue).Path
    if (-not $connectorPath) {
        throw "MariaDB-Connector/C-Verzeichnis nicht gefunden: $MariaDBConnectorRoot"
    }
    $configureArgs += "-DMariaDBConnector_ROOT:PATH=$connectorPath"
}

Push-Location $repoRoot
try {
    if ($Clean -and (Test-Path -LiteralPath $buildDir -PathType Container)) {
        Remove-Item -LiteralPath $buildDir -Recurse -Force
    }

    Invoke-NativeCommand -FilePath $cmakePath -Arguments $configureArgs
    Invoke-NativeCommand -FilePath $cmakePath -Arguments @(
        "--build",
        "--preset",
        $preset,
        "--target",
        "lebender-kalender"
    )

    if ($Tests) {
        Invoke-NativeCommand -FilePath $cmakePath -Arguments @("--build", "--preset", $preset)
        $ctestName = if ($windows) { "ctest.exe" } else { "ctest" }
        $ctestPath = Join-Path (Split-Path $cmakePath) $ctestName
        if (-not (Test-Path -LiteralPath $ctestPath -PathType Leaf)) {
            throw "ctest wurde neben cmake nicht gefunden: $ctestPath"
        }
        Invoke-NativeCommand -FilePath $ctestPath -Arguments @("--preset", $preset)
    }

    $executableName = if ($windows) { "lebender-kalender.exe" } else { "lebender-kalender" }
    $executable = Join-Path $buildDir $executableName
    if (Test-Path -LiteralPath $executable -PathType Leaf) {
        Write-Host "Anwendung erfolgreich gebaut: $executable"
    }
}
finally {
    Pop-Location
}
