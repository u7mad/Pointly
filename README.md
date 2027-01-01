<p align="center">
  <img src="Resources/Pointly.png" width="108" alt="Pointly">
</p>
<h1 align="center">Pointly</h1>
<p align="center">Animated mouse pointers for macOS and Windows</p>
<p align="center">
  <a href="#download">Download</a> ·
  <a href="#automatic-updates">Updates</a> ·
  <a href="#turn-a-png-into-a-pointer">Custom PNG</a> ·
  <a href="#shortcuts">Shortcuts</a> ·
  <a href="Docs/Build.md">Build from source</a>
</p>

Choose a hand, a paw or a magic wand, or turn your own PNG into a pointer. Place the click point on the tip of a drawing, set its size and try it over any window. Use presentation mode to point at a button without pressing it.

<p align="center">
  <a href="https://github.com/u7mad/Pointly/releases/download/v1.4.0/Pointly-Guide.mp4"><img src="Docs/Pointer-Demo.webp" width="720" alt="Pointly sword and wand click animations"></a>
</p>
<p align="center">
  <a href="https://github.com/u7mad/Pointly/releases/download/v1.4.0/Pointly-Guide.mp4">Watch the 18-second demo</a> ·
  <a href="https://github.com/u7mad/Pointly/releases/download/v1.4.0/Pointly-Guide.pdf">Download the interactive PDF guide</a>
</p>

## Download

| Platform | Processor | [Pointly 1.4.0](https://github.com/u7mad/Pointly/releases/tag/v1.4.0) |
| --- | --- | --- |
| macOS 13 or later | Apple silicon and Intel | [Download the universal DMG](https://github.com/u7mad/Pointly/releases/download/v1.4.0/Pointly-macOS.dmg) |
| Windows 10 or 11 | Intel or AMD | [Download Setup for x64](https://github.com/u7mad/Pointly/releases/download/v1.4.0/Pointly-Setup-x64.exe) |
| Windows 10 or 11 | Windows on Arm | [Download Setup for ARM64](https://github.com/u7mad/Pointly/releases/download/v1.4.0/Pointly-Setup-ARM64.exe) |

Quit any earlier version before installing.

- **Mac** — Open the DMG and drag Pointly into Applications. Eject the disk image and open Pointly from Applications.
- **Windows** — Run Setup for your processor. It installs Pointly for your account and offers a desktop shortcut.

Use the menu bar on Mac or the notification area on Windows to reopen Settings or quit. The Mac app is ad hoc signed and has not been notarized by Apple. The Windows installers are unsigned. Your system may display a warning on first launch.

## Automatic updates

**Upgrading from 1.3.0 or earlier?** Install 1.4.0 once using the links above. Earlier versions can only compare files already on your computer.

Open **Settings → Updates** to see the current version, check for a release or change either automatic setting.

- **Automatic checks** run at launch and every six hours while Pointly is open.
- **Automatic downloads** save the matching universal Mac disk image or Windows installer in the background. You can switch downloads off and check manually.
- **Open installer** verifies the download again and opens it when you are ready. On Mac, quit Pointly before replacing the app in Applications. On Windows, Pointly exits when Setup opens.

Both options start enabled. Pointly checks the latest stable release of [u7mad/Pointly](https://github.com/u7mad/Pointly/releases) and compares the file size and SHA-256 digest with GitHub's metadata. Your imported pictures and audio remain on your device.

## Turn a PNG into a pointer

<p align="center"><img src="Docs/Custom-PNG.png" width="680" alt="Pointly on macOS with a transparent arrow and its click point aligned to the tip"></p>

1. Open **Settings**. On Mac, choose the image tile at the far right of **General**. On Windows, open **Custom PNG**.
2. Select **Choose PNG** or drag a PNG onto the Mac editor. Try the [sample arrow](Resources/Sample.png).
3. Click or drag the marker to the exact pixel where a click should land. For the sample, use **X 14%** and **Y 5%**.
4. Adjust the size, opacity, rotation and horizontal reflection. The marker stays attached to the chosen point. The press animation and click ring can be switched on separately.
5. Show the pointer. To add a sound, choose **Custom PNG** in **Sound**. Use **Duplicate** to create a second sound profile without changing the first.

Pointly keeps a local copy and saves changes automatically. **Reset adjustments** keeps the image. **Remove** deletes Pointly’s copy and leaves the original file untouched. Use a PNG with visible pixels, up to 32 MiB, 8,192 pixels per side and 32 million pixels total. Pointly preserves the aspect ratio and limits its working image to 1,024 pixels on the longest side.

## Shortcuts

| Action | Mac | Windows |
| --- | --- | --- |
| Show or hide | Ctrl + Option + P | Ctrl + Alt + P |
| Presentation mode | Ctrl + Option + T | Ctrl + Alt + T |
| Point temporarily | Hold Ctrl + Option | Hold Ctrl + Left Alt |
| Built-in styles | Ctrl + Option + 1–9 | Ctrl + Alt + 1–9 |
| Custom PNG | Ctrl + Option + 0 | Ctrl + Alt + 0 |
| Leave presentation mode | Esc | Esc |
| Quit | Ctrl + Option + Q | Ctrl + Alt + Q |

The nine built-in styles are Tiny hand, Cat paw, Middle child, Classic arrow, Robot, Foam finger, Dragon, Sword and Magic wand. The sword leaves an arc at the click. The wand casts gold sparks. Pick sounds and set volume separately for each style. On Windows, custom sounds use mono or stereo PCM WAV, 8 or 16 bit, up to 15 seconds and 16 MiB. Mac accepts audio playable by the system.

Ordinary clicks pass through. Presentation mode and temporary pointing intercept clicks over the desktop. Test your presentation first, especially in exclusive full-screen apps and on protected system windows. If a recording includes a second arrow, check whether the recorder draws its own pointer.

## Credits

Developed by Ahmad · made by a7mad · [GitHub @u7mad](https://github.com/u7mad) · [X @u7madx](https://x.com/u7madx)

The wand chime is a trimmed, lower-volume edit of the supplied Freesound Community recording `freesound_community-magic-wand-6214.mp3`. The background cursor setting on macOS follows the technique documented in [Simone3/mac-hide-cursor](https://github.com/Simone3/mac-hide-cursor). See [build and verification notes](Docs/Build.md) for platform limitations and tests.
