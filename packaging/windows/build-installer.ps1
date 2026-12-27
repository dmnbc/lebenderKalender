param(
    [Parameter(Mandatory = $true)][string]$BuildDir,
    [Parameter(Mandatory = $true)][string]$Windeployqt,
    [Parameter(Mandatory = $true)][string]$Binarycreator,
    [Parameter(Mandatory = $true)][string]$MariaDbDll,
    [string]$Configuration = "Release"
)

$ErrorActionPreference = "Stop"
$repoRoot = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
$build = (Resolve-Path $BuildDir).Path

foreach ($tool in @($Windeployqt, $Binarycreator, $MariaDbDll)) {
    if (-not (Test-Path -LiteralPath $tool -PathType Leaf)) {
        throw "Werkzeug oder Laufzeitdatei nicht gefunden: $tool"
    }
}

$staging = Join-Path $build "installer-staging"
$qtifw = Join-Path $build "qtifw"
foreach ($path in @($staging, $qtifw)) {
    if (Test-Path -LiteralPath $path) {
        Remove-Item -LiteralPath $path -Recurse -Force
    }
}

& cmake --install $build --config $Configuration --prefix $staging
if ($LASTEXITCODE -ne 0) {
    throw "CMake-Installation fehlgeschlagen."
}

$binaryDirectory = Join-Path $staging "bin"
& $Windeployqt --dir $binaryDirectory (Join-Path $binaryDirectory "lebender-kalender.exe")
if ($LASTEXITCODE -ne 0) {
    throw "windeployqt fehlgeschlagen."
}
Copy-Item -LiteralPath $MariaDbDll -Destination $binaryDirectory -Force

New-Item -ItemType Directory -Path $qtifw -Force | Out-Null
Copy-Item -LiteralPath (Join-Path $repoRoot "packaging/qtifw/config") -Destination $qtifw -Recurse -Force
Copy-Item -LiteralPath (Join-Path $repoRoot "packaging/qtifw/packages") -Destination $qtifw -Recurse -Force
$packageData = Join-Path $qtifw "packages/org.lebenderkalender.app/data"
New-Item -ItemType Directory -Path $packageData -Force | Out-Null
Copy-Item -LiteralPath (Join-Path $staging "*") -Destination $packageData -Recurse -Force

$output = Join-Path $build "LebenderKalender-Setup.exe"
& $Binarycreator --config (Join-Path $qtifw "config/config.xml") --packages (Join-Path $qtifw "packages") $output
if ($LASTEXITCODE -ne 0) {
    throw "binarycreator fehlgeschlagen."
}
Write-Output $output
