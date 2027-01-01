# Pointly for Windows 1.4.0

Pointly runs on Windows 10 and 11. Choose x64 on Intel or AMD and ARM64 on Windows on Arm. Use the standalone executable directly, extract the ZIP, or run [Setup](Setup/README.md) to install the same executable for your Windows account. [QuickStart.txt](QuickStart.txt) lists the controls and the sound preset workflow.

## Updates

Settings > Updates checks the latest stable release in [u7mad/Pointly](https://github.com/u7mad/Pointly/releases). It runs on startup and every six hours while the app is open. Disable automatic checks or automatic downloads independently. The manual check remains available.

The updater uses WinHTTP on a worker thread and saves the native x64 or ARM64 installer to `%LOCALAPPDATA%\Pointly\Updates`. It checks the asset name, release URL, size and SHA-256 digest, adds the Windows Internet Zone marker and verifies the cached file again before launch. **Open installer** launches Setup and exits Pointly. Standalone users who want to stay portable can build the next version from source.

## Build

From the Pointly project root, use Python 3 and Zig 0.14.1.

```powershell
python -m pip install ziglang==0.14.1
python Windows/build.py
```

The build creates `dist/Pointly-Windows-x64.exe` and `dist/Pointly-Windows-ARM64.exe`, each with a matching ZIP. Use `--arch x64` or `--arch ARM64` to build one target. The script accepts a Zig executable on PATH or an absolute path in the `ZIG` environment variable. Set `RESOURCE_TOOL` to a separate Zig RC-compatible executable if needed. Build the standalone versions before [building the installers](Setup/README.md#building-and-checking-both-packages).

## Verification

On Windows, choose the corresponding architecture and run the rendering smoke test.

```powershell
python Windows/build.py --arch x64 --test
```

This invokes `--self-test` and renders the panel, menu, seven settings pages and ten pointers in memory. It checks the executable version, wand audio format, duration and playback flags, sword effects, gold spell pixels, custom PNG controls, the logo, alpha, control bounds, keyboard focus and slider positions. It leaves user settings and the system cursor alone.

Portable tests cover preference migration from 1.0 through 1.2.1, the one-time wand update, shortcut conflicts, independent preset copies, Unicode names, damaged data, duplicate button events, all thirteen built-in sounds, PCM WAV conversion, PNG header limits and hotspot geometry. These tests also run on macOS and Linux.

```sh
c++ -std=c++17 -O2 Windows/Tests.cpp -o /tmp/pointly-windows-tests
/tmp/pointly-windows-tests
```

### Windows desktop checks

1. Enable Pointly with Ctrl + Alt + P. Move across the desktop, Explorer, text fields, links and window boundaries, including displays with different scaling. Only the Pointly pointer should be visible. In normal mode each click should reach the target once. Toggle off and verify that the native cursor returns, even when the mouse stays still.
2. Turn on presentation mode or hold Ctrl + Alt. Confirm the shield blocks clicks on other apps. Test Esc and release the held shortcut. Check the tray menu and Settings while the pointer is active.
3. Select Magic wand with Ctrl + Alt + 9. A tap should trigger a golden spell at the click location and one sound. Move away during the spell. The burst should remain at the click location. Show and hide should be silent on the stock wand. Try a quick double-click. Each click casts a spell while the first Magic sound finishes uninterrupted. The next tap after the clip ends should play the sound again immediately. Test Ctrl + Alt + 8 for the sword strike, with **Show slash on taps** on and off.
4. Import a custom tap WAV for Tiny hand. Duplicate and rename that preset. Choose a second WAV, change volume and save. Switch through both presets and another pointer, quit and reopen. Verify all selections and volumes, then delete one copy and check the surviving preset. Newly imported WAVs should continue working after moving the originals.
5. Verify cursor restoration on Quit, session lock and return. In a disposable test session, identify the main process by its command line, then end **only that process** while the overlay is active. The separate `--cursor-guard` process should immediately restore the cursor and exit.

6. Select **Custom PNG** in Settings and choose a transparent, non-square image. Drag the hotspot near a corner. Check opacity, rotation, mirror, size, press effect and click ring. Show the image with Ctrl + Alt + 0. Move the source file and restart Pointly. Check your settings, replace the image and try a damaged file. Confirm the last valid image survives. Remove the managed copy and verify the original remains intact.
7. In **About**, check the developer credit for Ahmad (a7mad). The GitHub and X buttons open [@u7mad](https://github.com/u7mad) and [@u7madx](https://x.com/u7madx) respectively.

A secure desktop, an app with higher privileges, a recorder drawing a separate cursor or an exclusive full-screen app can change what is visible. Use native Windows builds for testing, as the Magnification API has limitations under emulation.

## Architecture

- `Main.cpp` owns the message loop, tray, global shortcuts and presentation surface. The regular overlay is click-through. Only presentation and push-to-poke add a separate input shield. Registered raw input is the sole source of tap events. If registration fails, button polling takes over. The button latch filters repeated down events and brief duplicate pairs. Pointly controls and sound previews bypass ordinary tap handling.
- `CursorVisibility.hpp` starts a second copy of the same executable when the first pointer is rendered. The child uses [MagShowSystemCursor](https://learn.microsoft.com/windows/win32/api/magnification/nf-magnification-magshowsystemcursor) to control desktop cursor visibility. It watches the parent process handle, an exit event and a heartbeat. If drawing stalls for 1.4 seconds, it releases the cursor. The parent also has a fallback restore path for child failure. This leaves the user's Windows cursor scheme intact.
- `Canvas.hpp` maps vector paths to GDI+, uses a premultiplied 32-bit back buffer and draws each transformed PNG around its source hotspot. `Views.hpp` builds the controls and hit regions. `Host.hpp` maps logical pixels to monitors, handles sound playback through one asynchronous channel, and integrates with Windows. Magic uses the [WinMM SND_NOSTOP flag](https://learn.microsoft.com/previous-versions/dd743680%28v%3Dvs.85%29) to let the current recording finish. Other sounds retain their usual retrigger behavior.
- `Preferences.hpp` and `Presets.hpp` define versioned data in `HKCU\Software\Pointly`. The active sound preset for each pointer, custom WAV references, volume, single-tap setting and transition choice are saved in `SoundProfiles`. On upgrade, the stock 1.1.0 wand preset with Magic and Swoosh switches its transition to Off once. Version 1.3 sets retired tap IDs to Off while preserving other settings and custom selections. Imported WAV copies live in `%LOCALAPPDATA%\Pointly\Sounds`. Duplicates can share files. The app removes an imported copy only when no preset still references it. Old 1.0 custom sounds still refer to their original files until reimported.
- Optional startup uses the `Pointly` value under `HKCU\Software\Microsoft\Windows\CurrentVersion\Run`. The `--login` argument keeps Settings closed on sign-in.
- Shared motion, artwork, spell effects and sounds are in `Core`. The wand uses a trimmed 2.400-second 44.1 kHz mono 16-bit PCM sample from `Resources/Magic.wav`, packed in `Core/MagicSamples.hpp`. Rebuild both platforms after changing the shared files.
- `Png.hpp` checks PNG dimensions, decodes a file through Windows GDI+, and caches a 32-bit premultiplied bitmap up to 1024 px on its long edge. A validated copy of the original file is saved at `%LOCALAPPDATA%\Pointly\Pointer.png`. Image size, opacity, clockwise rotation, horizontal mirror, press animation, click ring and source hotspot are stored separately in `ImageSettings`. Reset keeps the PNG. Remove deletes only the managed copy.
