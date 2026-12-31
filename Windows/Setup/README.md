# Pointly Setup for Windows

Choose **Pointly-Setup-x64.exe** on Intel or AMD PCs and **Pointly-Setup-ARM64.exe** on Windows on Arm. The installer checks for Windows 10 or later and the appropriate native CPU. Each package contains the corresponding standalone application and works offline.

Setup installs `Pointly.exe` and `Uninstall.exe` under `%LOCALAPPDATA%\Programs\Pointly` for the current account. Open **Pointly** from Start. The last page offers a desktop shortcut and an option to open the app immediately. The wizard runs with the user's ordinary permissions. The release files have no Authenticode signature.

Running Setup again updates the application in place. If Pointly is open, the wizard asks before closing it through its normal shutdown routine. The application keeps its preferences, shortcuts, and saved sound profiles. An existing Pointly login setting moves to the installed program. A clean install leaves automatic startup off.

Use **Settings → Apps → Installed apps → Pointly → Uninstall** to remove the program and its shortcuts. Uninstall removes the installed application's login entry and keeps the user's preferences, custom sounds, and unrelated files.

## Building and checking both packages

Use Python 3.9 or newer, NSIS 3 with Unicode support and `x64.nsh` ARM64 detection, and optionally 7-Zip. The tested cross-build toolchain uses NSIS 3.13 and 7-Zip 26.06. From the Pointly root, build the portable binaries first.

```powershell
python Windows/build.py --arch both
python Windows/Setup/build.py --verify
python Windows/Setup/build.py --verify-only
```

The first command uses the Zig toolchain described in [Windows/README.md](../README.md). The second checks the portable PE machine type and file version against `Windows/Pointly.rc`, then builds and verifies both installers. The last checks packages already in `dist`. Add `--arch x64` or `--arch ARM64` to any command to process a single CPU. A plain `python Windows/Setup/build.py` builds without the 7-Zip extraction checks.

Set `MAKENSIS` and `SEVENZIP` to full executable paths if the tools are outside PATH and the usual Windows locations. For a relocatable NSIS build, set `NSISDIR` to the directory containing `Include`, `Stubs` and `Plugins`. On a Mac, `brew install makensis sevenzip` supplies the two tools.

NSIS uses a small x86 Unicode wizard on both architectures. The app it installs is native x64 or ARM64. The extraction check verifies that the staged program matches the portable binary byte for byte and that an uninstaller with matching version metadata is present. This check runs on a Mac without launching Windows programs.

## Native Windows lifecycle test

In a clean Windows test account or disposable VM, run the following command from the Pointly root in native 64-bit PowerShell.

```powershell
.\Windows\Setup\Test-Install.ps1
```

The script checks for existing Pointly data, installs silently, verifies the Start shortcut, installed app identity, binary and rendering test, then repeats the install. It uninstalls and checks that unrelated files survive. The interactive desktop option and closing an open app can be checked separately through the wizard.

## Artwork

The checked-in `Wizard.bmp` is ready to compile on every build host. The sidebar uses the same app icon as macOS and Windows. To regenerate it from [Pointly.png](../../Resources/Pointly.png), run these commands in `Windows/Setup` on a Mac with command-line developer tools. If you changed the vector drawing, first run `../../Resources/MakeIcons.sh`.

```sh
clang++ -std=c++17 Wizard.cpp -framework CoreGraphics -o /tmp/pointly-wizard
/tmp/pointly-wizard
```

