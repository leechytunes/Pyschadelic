; Inno Setup script: Windows installer for Pyschadelic (VST3 + standalone). Built by .github/workflows/build-installers.yml
#define AppVersion "3.1.0"
[Setup]
AppName=Pyschadelic
AppVersion={#AppVersion}
AppPublisher=Pyschadelic Audio
DefaultDirName={autopf}\Pyschadelic
DefaultGroupName=Pyschadelic
OutputDir=..\..\..\dist
OutputBaseFilename=Pyschadelic-Windows-Installer
Compression=lzma2
SolidCompression=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
DisableProgramGroupPage=yes
UninstallDisplayName=Pyschadelic

[Files]
; the VST3 plug-in goes where every DAW looks for it
Source: "..\..\..\build\Pyschadelic_artefacts\Release\VST3\Pyschadelic.vst3\*"; DestDir: "{commoncf64}\VST3\Pyschadelic.vst3"; Flags: recursesubdirs createallsubdirs ignoreversion
; the standalone app
Source: "..\..\..\build\Pyschadelic_artefacts\Release\Standalone\Pyschadelic.exe"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{group}\Pyschadelic"; Filename: "{app}\Pyschadelic.exe"
Name: "{group}\Uninstall Pyschadelic"; Filename: "{uninstallexe}"

[Run]
Filename: "{app}\Pyschadelic.exe"; Description: "Open Pyschadelic now"; Flags: nowait postinstall skipifsilent unchecked
