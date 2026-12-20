; A single installation engine: the EXE delivers and invokes the same MSI.
; Windows Installer owns upgrades, shortcuts and Add/Remove Programs.
Unicode true
Name "Naval Battle / Amiral Batti"
OutFile "${OUTPUT_PATH}"
RequestExecutionLevel admin
SilentInstall normal
AutoCloseWindow true
ShowInstDetails show
SetCompressor /SOLID lzma

Section "Install Naval Battle"
    InitPluginsDir
    SetOutPath "$PLUGINSDIR"
    File /oname=battleships.msi "${MSI_PATH}"
    IfSilent silent normal
normal:
    ExecWait '"$SYSDIR\msiexec.exe" /i "$PLUGINSDIR\battleships.msi"' $0
    Goto done
silent:
    ExecWait '"$SYSDIR\msiexec.exe" /i "$PLUGINSDIR\battleships.msi" /qn /norestart' $0
done:
    SetErrorLevel $0
SectionEnd
