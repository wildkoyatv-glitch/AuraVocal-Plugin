; ==============================================================================
;  Axeia Vocal - Windows installer (needs Inno Setup 6.3 or later)
;
;  Build the plugin first (see README_BUILD.md), then from the project root:
;      "C:\Program Files (x86)\Inno Setup 6\ISCC.exe" Installer\Windows_Installer.iss
;
;  Output: Installer\Output\AxeiaVocal_Windows_Setup.exe
; ==============================================================================

#define AppName      "Axeia Vocal"
#define AppVersion   "1.0.0"            ; keep in step with Plugin/CMakeLists.txt
#define AppPublisher "Aklatan Ni Pepe V3"
#define PluginBundle SourcePath + "..\Plugin\build\AxeiaVocal_artefacts\Release\VST3\AxeiaVocal.vst3"

; A VST3 is a folder on Windows; the actual plugin binary is inside it.
#if !FileExists(PluginBundle + "\Contents\x86_64-win\AxeiaVocal.vst3")
  #error AxeiaVocal.vst3 was not found. Build the plugin in Release mode first, see README_BUILD.md.
#endif

[Setup]
; Never change AppId: Windows uses it to recognise upgrades of this product.
AppId={{55183AAD-3C6F-4683-B967-1D5D8B0A5B9D}
AppName={#AppName}
AppVersion={#AppVersion}
AppVerName={#AppName} {#AppVersion}
AppPublisher={#AppPublisher}
VersionInfoVersion={#AppVersion}

; Only the uninstaller goes here. The plugin goes to the shared VST3 folder.
DefaultDirName={autopf}\{#AppName}
DisableDirPage=yes
DisableProgramGroupPage=yes
DisableWelcomePage=no
UninstallDisplayName={#AppName} (VST3)

ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
MinVersion=10.0

OutputDir=Output
OutputBaseFilename=AxeiaVocal_Windows_Setup
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Messages]
WelcomeLabel1=Welcome to the {#AppName} Setup Wizard
WelcomeLabel2=This will install the {#AppName} {#AppVersion} vocal channel strip by {#AppPublisher} (VST3, 64-bit) on your computer.%n%nPlease close your DAW before continuing.
FinishedLabelNoIcons={#AppName} has been installed.%n%nOpen your DAW and rescan plugins if it does not appear right away.

[InstallDelete]
; Clears the previous version, so that no outdated files stay in the bundle.
Type: filesandordirs; Name: "{commoncf64}\VST3\AxeiaVocal.vst3"

[Files]
Source: "{#PluginBundle}\*"; DestDir: "{commoncf64}\VST3\AxeiaVocal.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\AxeiaVocal.vst3"
