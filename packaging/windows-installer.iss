; Inno Setup script for Alpha Caribe (VST3, Windows x64)
#ifndef AppVersion
  #define AppVersion "1.0.0"
#endif
#ifndef SourceDir
  #define SourceDir "..\build\AlphaCaribe_artefacts\Release\VST3"
#endif

[Setup]
AppId={{6C1F3B7A-8E2D-4A9B-9C51-A1C4CA21BE01}
AppName=Alpha Caribe
AppVersion={#AppVersion}
AppPublisher=Alpha
AppPublisherURL=https://github.com/djfabiobachata/Alpha-Caribe
DefaultDirName={commoncf64}\VST3
DisableDirPage=no
DirExistsWarning=no
DisableProgramGroupPage=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputBaseFilename=Alpha-Caribe-v{#AppVersion}-Windows-Setup
Compression=lzma2
SolidCompression=yes
PrivilegesRequired=admin
UninstallDisplayName=Alpha Caribe
WizardStyle=modern

[Files]
Source: "{#SourceDir}\Alpha Caribe.vst3\*"; DestDir: "{app}\Alpha Caribe.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs

[UninstallDelete]
Type: filesandordirs; Name: "{app}\Alpha Caribe.vst3"
