#ifndef PluginVersion
  #error PluginVersion is required
#endif
#ifndef PluginBundle
  #error PluginBundle is required
#endif

[Setup]
AppId=MaxxClipper.VST3
AppName=MaxxClipper
AppVersion={#PluginVersion}
AppPublisher=Juan A. Campos Esteves
DefaultDirName={commoncf64}\VST3
DisableDirPage=yes
DisableProgramGroupPage=yes
UsePreviousAppDir=no
PrivilegesRequired=admin
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
UninstallFilesDir={commonappdata}\MaxxClipper\Uninstall
OutputBaseFilename=MaxxClipper-{#PluginVersion}-Windows-Setup
Compression=lzma2
SolidCompression=yes
WizardStyle=modern

[Files]
Source: "{#PluginBundle}\*"; DestDir: "{app}\MaxxClipper.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs

[Messages]
FinishedLabel=MaxxClipper VST3 is installed. In FL Studio, open Options > Manage plugins, then select Find installed plugins.
