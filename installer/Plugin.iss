; SPDX-License-Identifier: GPL-3.0-or-later
; Plugin.iss - the installer of one Tommy plug-in. Made by installer\make.ps1, which passes:
;   Name (TommyPiano), Version (0.1.0), Id (the plug-in's own GUID, never changed), Bundle (the built .vst3 folder),
;   Repo (its folder: LICENSE and CREDITS.md are shown from there), Output (where Setup.exe goes), What (one line for people)
; The plug-in goes where VST3 hosts look: Common Files\VST3 for everybody, or, without administrator rights, the user's own
; %LOCALAPPDATA%\Programs\Common\VST3 (both from the VST3 specification). The uninstaller lives apart, so the VST3 folder
; holds only plug-ins.

[Setup]
AppId={{{#Id}}
AppName={#Product}
AppVersion={#Version}
AppVerName={#Product} {#Version}
AppPublisher=Tommy Leonhardsen
AppPublisherURL=https://github.com/aweussom/{#Product}
AppSupportURL=https://github.com/aweussom/{#Product}/issues
AppComments={#What}
DefaultDirName={autocf}\VST3
DisableDirPage=yes
DisableProgramGroupPage=yes
DisableReadyPage=no
UninstallFilesDir={autopf}\Tommy\{#Name}
UninstallDisplayName={#Product} (VST3)
PrivilegesRequired=admin
PrivilegesRequiredOverridesAllowed=dialog commandline
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0.17763
LicenseFile={#Repo}\LICENSE
InfoBeforeFile={#Repo}\CREDITS.md
OutputDir={#Output}
OutputBaseFilename={#Product}-Setup
Compression=lzma2/max
SolidCompression=yes
LZMANumBlockThreads=4
LZMAUseSeparateProcess=yes
WizardStyle=modern
CloseApplications=no

[Languages]
Name: "en"; MessagesFile: "compiler:Default.isl"
Name: "no"; MessagesFile: "compiler:Languages\Norwegian.isl"

[InstallDelete]
; an older copy goes first, so nothing of it is left behind in the bundle
Type: filesandordirs; Name: "{app}\{#Product}.vst3"
Type: filesandordirs; Name: "{app}\{#Name}.vst3"

[Files]
Source: "{#Bundle}\*"; DestDir: "{app}\{#Product}.vst3"; Flags: recursesubdirs createallsubdirs ignoreversion

[UninstallDelete]
Type: filesandordirs; Name: "{app}\{#Product}.vst3"
