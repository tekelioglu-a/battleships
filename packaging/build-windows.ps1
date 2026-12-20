# Use from a Qt 6.8 MinGW shell. The compiler, Ninja, CMake, WiX 3 and
# NSIS must be on PATH. All tests run against the actual production code.
param([string]$Cxx = "g++", [int]$Jobs = 2)
$ErrorActionPreference = "Stop"
function Invoke-Checked {
    param([string]$Program)
    & $Program @args
    if ($LASTEXITCODE -ne 0) { throw "$Program failed ($LASTEXITCODE)" }
}
$Root = (Resolve-Path "$PSScriptRoot/..").Path
Push-Location $Root
try {
    $TestFailed = $false
    foreach ($Config in @("Debug", "Release")) {
        $Build = Join-Path $Root "build-package-$($Config.ToLower())"
        Invoke-Checked cmake -S $Root -B $Build -G Ninja "-DCMAKE_BUILD_TYPE=$Config" "-DCMAKE_CXX_COMPILER=$Cxx" "-DBATTLESHIPS_ENABLE_PACKAGING=ON"
        Invoke-Checked cmake --build $Build --parallel $Jobs
        # Keep native installers available for diagnosis even when a regression
        # fails. The script still exits unsuccessfully after packaging.
        & ctest --test-dir $Build --output-on-failure
        if ($LASTEXITCODE -ne 0) { $TestFailed = $true }
    }
    $Dist = Join-Path $Root "dist"
    New-Item -ItemType Directory -Force $Dist | Out-Null
    Invoke-Checked cpack --config "$Root/build-package-release/CPackConfig.cmake" -G WIX -B $Dist
    $MsiFiles = @(Get-ChildItem $Dist -Filter "Battleships-*-Windows-x64.msi")
    if ($MsiFiles.Count -ne 1) { throw "Expected one MSI output; clean dist first" }
    $Msi = $MsiFiles[0]
    if (-not $Msi) { throw "MSI output not found" }
    $Exe = Join-Path $Dist ($Msi.BaseName + "-Setup.exe")
    $Nsis = Get-Command makensis -ErrorAction SilentlyContinue
    if ($Nsis) { $NsisPath = $Nsis.Source } else { $NsisPath = "${env:ProgramFiles(x86)}\NSIS\makensis.exe" }
    Invoke-Checked $NsisPath "/DMSI_PATH=$($Msi.FullName)" "/DOUTPUT_PATH=$Exe" "$Root/packaging/windows/setup.nsi"
    Get-FileHash -Algorithm SHA256 $Msi.FullName,$Exe | Format-Table
    if ($TestFailed) { throw "Regression tests failed: installers are TEST CANDIDATES only" }
} finally {
    Pop-Location
}
