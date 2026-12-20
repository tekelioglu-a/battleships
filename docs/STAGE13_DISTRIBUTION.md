# Stage 13 — Distribution (v0.13.0)

Developer: Karen Büyükaşıkoğlu, (C) 2026.

## End users

Windows 10/11 64-bit: use EITHER the MSI or the Setup EXE, not both. The EXE
contains the same MSI and passes installation to Windows Installer. Both
require administrator approval and create the same installed product.
Use Start > Naval Battle or Windows Settings > Apps to uninstall. The
installers are unsigned; Windows may display a warning. No Qt SDK is needed.

For Ubuntu 24.04 LTS x86-64, download the DEB, open a terminal in its directory,
and run:

    sudo apt install ./battleships_0.13.0-3ubuntu24.04_amd64.deb

An Internet connection and working Ubuntu repositories are required the first
time if dependencies are missing. APT installs the dependencies automatically.
The game appears in the applications menu as Naval Battle / Amiral Battı, or
can be launched with `battleships`. To remove it:

    sudo apt remove battleships

Application settings and saved games live in the existing per-user storage;
uninstall does not intentionally remove them. No custom APT repository is
required for local DEB installation. A repository can be added later for
automatic update distribution. Other Linux distributions, releases, and CPU
architectures require their own builds; do not force Ubuntu DEBs on them.

## Developers: Ubuntu 24.04

    sudo apt update
    sudo apt install build-essential cmake ninja-build qt6-base-dev qt6-multimedia-dev libxkbcommon-dev dpkg-dev file
    BATTLESHIPS_DEB_REVISION=3ubuntu24.04 ./packaging/build-linux.sh

The script builds and tests independent Debug and Release trees. Only the
Release executable is packaged. CPack calls dpkg-shlibdeps to calculate
minimum runtime package versions from the linked libraries. Qt platform
plugins are an explicit runtime dependency because they are loaded dynamically.
The DEB generates a desktop launcher and icon and installs documentation
below /usr/share/doc/battleships. Examine it with:

    dpkg-deb -I dist/*.deb
    dpkg-deb -c dist/*.deb
    sudo apt install ./dist/*.deb
    QT_QPA_PLATFORM=offscreen /usr/bin/battleships --smoke-test
    sudo apt remove battleships

## Developers: Windows

Use a Windows x64 host with Qt 6.8.3 MinGW 13.1 64-bit (including Qt Multimedia),
CMake, Ninja, WiX Toolset 3.x and NSIS 3.x. Ensure the matching MinGW and Qt
bin directories and WiX and NSIS executables are on PATH. In PowerShell, set
CMAKE_PREFIX_PATH to the Qt kit directory if it is not already discoverable.
Run:

    ./packaging/build-windows.ps1

Alternatively the GitHub Actions distribution workflow builds the two
configurations, runs CTest, creates both installers, installs and removes each
on the disposable Windows runner, and uploads them as an artifact. It also
builds and tests the Ubuntu 24.04 package on a native runner. Download the ZIP
artifacts from the workflow run page, extract, and select one Windows installer
or the Ubuntu DEB. The workflow does not automatically publish a release. If the Windows job fails, any retained installers are test candidates, not approved releases.

The MSI UpgradeCode is stable across releases. WiX creates the installer,
Qt deployment gathers the DLLs and Qt plugins, and NSIS wraps the MSI. There
is no duplicate installation logic. This packaging configuration is for x64,
not ARM64 or 32-bit. Always test upgrades, removal, real audio and the desktop
on a clean end-user PC before public release.

## Distribution and licensing

The developer copyright notice is unchanged. Qt and the other shipped
libraries retain their separate licenses. The preliminary third-party notices
in packaging/third-party are included with the application; they are not a
fully audited binary-specific license/source manifest. Before redistributing
Windows installers, identify the exact runtime DLLs, obtain the corresponding
source and licenses (including multimedia/backend and compiler-runtime
dependencies), and make the required source and notices available yourself.
Links to upstream source alone are not necessarily sufficient. Preserve LGPL
library replacement and debugging rights. Do not claim a commercial Qt license
or new application license without authorization. Consider signing the Windows
installers with a valid publisher certificate before wider distribution.

## Learning objective

Separate building, installing, packaging, and distributing. A compiler and Qt
SDK are development dependencies. DLLs, shared libraries and plugins are
runtime dependencies. Windows packages bundle runtime files; Debian packages
ask APT to install the compatible shared libraries from the distribution.
CMake install rules define the payload; CPack generates native packages;
CI makes the build/test process repeatable.
