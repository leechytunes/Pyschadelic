; Inno Setup script: Windows installer for Psychedelic (VST3 + standalone). Built by .github/workflows/build-installers.yml
#define AppVersion "3.1.0"
[Setup]
AppName=Psychedelic
AppVersion={#AppVersion}
AppPublisher=Psychedelic Audio
DefaultDirName={autopf}\Psychedelic
DefaultGroupName=Psychedelic
OutputDir=..\..\..\dist
OutputBaseFilename=Psychedelic-Windows-Installer
Compression=lzma2
SolidCompression=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
DisableProgramGroupPage=yes
UninstallDisplayName=Psychedelic

[Files]
; the VST3 plug-in goes where every DAW looks for it
Source: "..\..\..\build\Psychedelic_artefacts\Release\VST3\Psychedelic.vst3\*"; DestDir: "{commoncf64}\VST3\Psychedelic.vst3"; Flags: recursesubdirs createallsubdirs ignoreversion
; the standalone app
Source: "..\..\..\build\Psychedelic_artefacts\Release\Standalone\Psychedelic.exe"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{group}\Psychedelic"; Filename: "{app}\Psychedelic.exe"
Name: "{group}\Uninstall Psychedelic"; Filename: "{uninstallexe}"

[Run]
Filename: "{app}\Psychedelic.exe"; Description: "Open Psychedelic now"; Flags: nowait postinstall skipifsilent unchecked
