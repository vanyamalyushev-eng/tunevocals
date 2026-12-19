#define MyAppName "tunevocals"
#define MyAppVersion "0.2.0"
#define MyAppPublisher "Tunevocals Audio"
#define PluginFolder "..\build\tunevocals_artefacts\Release\VST3\tunevocals.vst3"

[Setup]
AppId={{8E65E8F4-4B5D-4D17-AE4B-7C4F0C4A5D21}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
DefaultDirName={commoncf}\VST3\tunevocals.vst3
DisableDirPage=yes
DisableProgramGroupPage=yes
OutputDir=Output
OutputBaseFilename=tunevocals-Setup-0.2.0-x64
ArchitecturesInstallIn64BitMode=x64
PrivilegesRequired=admin
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
Uninstallable=yes

[Files]
Source: "{#PluginFolder}\*"; DestDir: "{app}"; Flags: recursesubdirs createallsubdirs ignoreversion

[Icons]
Name: "{group}\Uninstall tunevocals"; Filename: "{uninstallexe}"
