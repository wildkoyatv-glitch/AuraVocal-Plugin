# Axeia Vocal: build and installer guide

Axeia Vocal by Aklatan Ni Pepe V3 is a vocal channel strip plugin: VST3 on Windows, VST3 and Audio Unit on macOS.

```
AxeiaVocal/
├── JUCE/               you add this in step 1
├── Plugin/             source code and CMakeLists.txt
├── Installer/          Windows and macOS installer scripts
├── UI_Preview/         screenshots
└── README_BUILD.md
```

Run every command from the project folder, the one that contains this file.

## 1. Get JUCE (both systems)

You need [Git](https://git-scm.com). Axeia Vocal needs JUCE 8 or later and was developed with 9.0.7.

```
git clone --depth 1 --branch 9.0.7 https://github.com/juce-framework/JUCE.git
```

## 2. Windows

**Install once**

- [Visual Studio](https://visualstudio.microsoft.com) 2022 or later, with the **Desktop development with C++** workload
- [CMake](https://cmake.org/download/) 3.22 or later
- [Inno Setup](https://jrsoftware.org/isdl.php) 6.3 or later

**Build the plugin**, in PowerShell:

```powershell
cmake -S Plugin -B Plugin/build -A x64
```

```powershell
cmake --build Plugin/build --config Release --parallel
```

Result: `Plugin\build\AxeiaVocal_artefacts\Release\VST3\AxeiaVocal.vst3`. This is a folder, which is normal for VST3.

**Build the installer**

```powershell
& "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe" Installer\Windows_Installer.iss
```

If Inno Setup is installed somewhere else, open `Installer\Windows_Installer.iss` in it and choose **Build > Compile**.

Result: `Installer\Output\AxeiaVocal_Windows_Setup.exe`. It installs to `C:\Program Files\Common Files\VST3\AxeiaVocal.vst3`. Users can uninstall it from Windows Settings, under installed apps.

## 3. macOS

**Install once**

- Xcode from the App Store. Open it once so that it finishes setting up.
- CMake 3.22 or later, for example with [Homebrew](https://brew.sh): `brew install cmake`

**Build the plugin**, in Terminal:

```bash
cmake -S Plugin -B Plugin/build -G Xcode
```

```bash
cmake --build Plugin/build --config Release --parallel
```

To use Clang through Makefiles instead of an Xcode project, replace the first command with this one. Delete `Plugin/build` first if you already used the other.

```bash
cmake -S Plugin -B Plugin/build -DCMAKE_BUILD_TYPE=Release
```

Results, both Universal Binaries (Intel and Apple Silicon):

- `Plugin/build/AxeiaVocal_artefacts/Release/VST3/AxeiaVocal.vst3`
- `Plugin/build/AxeiaVocal_artefacts/Release/AU/AxeiaVocal.component`

**Build the installer**

```bash
bash Installer/Build_Mac_Installer.sh
```

Result: `Installer/Output/AxeiaVocal_macOS_Installer.pkg`. It installs to `/Library/Audio/Plug-Ins/VST3` and `/Library/Audio/Plug-Ins/Components`.

**Check the Audio Unit** after installing it:

```bash
auval -v aufx Axvc Anpv
```

**Uninstall**

```bash
sudo rm -rf "/Library/Audio/Plug-Ins/VST3/AxeiaVocal.vst3" "/Library/Audio/Plug-Ins/Components/AxeiaVocal.component"
```

## 4. Before you sell it

**Sign the macOS installer.** Without this, other Macs block it with a security warning. You need a paid Apple Developer account with a *Developer ID Application* and a *Developer ID Installer* certificate. Save your login once:

```bash
xcrun notarytool store-credentials axeiavocal --apple-id YOUR_APPLE_ID --team-id YOUR_TEAM_ID
```

Then build the installer like this:

```bash
APP_SIGN_ID="Developer ID Application: Your Name (TEAMID)" \
INSTALLER_SIGN_ID="Developer ID Installer: Your Name (TEAMID)" \
NOTARY_PROFILE="axeiavocal" \
bash Installer/Build_Mac_Installer.sh
```

**Sign the Windows installer** with a code-signing certificate and `signtool`. Otherwise Windows SmartScreen may warn users.

**Also check:**

- **Product identity.** The company name, bundle ID and plugin codes are set in `Plugin/CMakeLists.txt` and repeated in both installer scripts. Never change the bundle ID, the codes or the installer `AppId` after the first release, because DAWs and installers use them to recognise the plugin.
- **Version number.** It is set in `Plugin/CMakeLists.txt` and in `Installer/Windows_Installer.iss`. The macOS script reads it from the plugin.
- **Artist names.** Using real artists' names commercially can raise publicity-rights and trademark problems. Get legal advice, or rename the presets in `Plugin/Source/ArtistPresets.h`.
- **JUCE licence.** Closed-source commercial plugins generally need a commercial [JUCE licence](https://juce.com/get-juce/).
- **Real-world testing.** Try the plugin in several DAWs on both systems, with real vocals.

## Problems

| Message or symptom | Fix |
|---|---|
| `JUCE was not found` | Do step 1. The `JUCE` folder must be next to `Plugin`. |
| `Axeia Vocal is 64-bit only` | Add `-A x64` to the first command, and delete `Plugin/build` first. |
| Errors after moving the project or changing generator | Delete `Plugin/build` and start again from the first `cmake` command. |
| `AxeiaVocal.vst3 was not found` from an installer script | Build the plugin in Release mode first. |
| The DAW does not show the plugin | Rescan plugins. On macOS, restart the Mac if Logic Pro still does not list it. |
