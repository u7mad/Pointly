# Building Pointly

The SwiftUI/AppKit and Win32 applications use the same C++17 motion and drawing code. The checked-in app icons, installer artwork and embedded wand sample let either platform build independently. All outputs go to `dist/`.

## macOS

Install Xcode Command Line Tools. Run these commands at the repository root.

```sh
./Build.command
./Tests/Check.command
./Tests/Demo.command --png
```

The default build produces a Universal 2 app at `dist/Pointly.app`. Set `ARCHS=arm64` for a local Apple Silicon build. The default ad hoc signature is for local use. Set `SIGN_IDENTITY` for an available signing identity. Signing and notarization are separate steps.

The optional `TEST_CURSOR=1 ./Tests/Check.command` exercise temporarily hides the cursor. Close any running Pointly overlay before using that test. The background-visibility setting in [Cursor.swift](../Mac/Cursor.swift) depends on an optional WindowServer property. If it becomes unavailable, the system pointer may remain visible in other applications.

### Build the disk image

Build both architectures with `./Build.command`. Create a Python environment outside the repository and run the disk image builder on macOS.

```sh
python3 -m venv "$HOME/.venvs/pointly-dmg"
"$HOME/.venvs/pointly-dmg"/bin/python -m pip install dmgbuild==1.6.5
"$HOME/.venvs/pointly-dmg"/bin/python Mac/DMG/build.py
```

The builder checks the signature and both CPU architectures. It renders the [disk artwork](../Mac/DMG/DiskArtwork.swift) at two resolutions, sets the Finder window and icon positions and links to Applications. The output is an uncompressed, read-only `dist/Pointly-macOS.dmg`.

## Windows

Use Python 3 and Zig 0.14.1. Install NSIS and 7-Zip for installer creation and verification.

```powershell
python -m pip install ziglang==0.14.1
python Windows/build.py --arch both
python Windows/Setup/build.py --verify
```

Run `python Windows/build.py --arch x64 --test` on a matching Windows PC, or replace x64 with ARM64. [Windows development notes](../Windows/README.md) and [setup tests](../Windows/Setup/README.md) cover native rendering, shortcuts, installation and removal. The Windows installer verifies each payload against its standalone executable during release testing.

## Source map

| Component | Files |
| --- | --- |
| Movement, rotation, clicks and drawing bounds | [Pointer.hpp](../Core/Pointer.hpp) |
| Imported image geometry, click ring and fallback | [Image.hpp](../Core/Image.hpp) |
| Mac image decoding and click point editor | [Preferences.swift](../Mac/Preferences.swift), [PNGEditor.swift](../Mac/PNGEditor.swift), [Bridge.cpp](../Mac/Bridge.cpp) |
| Windows PNG storage, decoding and controls | [Png.hpp](../Windows/Png.hpp), [ImageSettings.hpp](../Windows/ImageSettings.hpp), [Views.hpp](../Windows/Views.hpp) |
| Built-in pointers | [Art.hpp](../Core/Art.hpp), [Hands.hpp](../Core/Hands.hpp), [Relics.hpp](../Core/Relics.hpp) |
| Sword and magic effects | [Slash.hpp](../Core/Slash.hpp), [Spell.hpp](../Core/Spell.hpp) |
| Sounds and profiles | [Sound.hpp](../Core/Sound.hpp), [Profiles.swift](../Mac/Profiles.swift), [Presets.hpp](../Windows/Presets.hpp) |

The image hotspot is normalized in the source bitmap from its top left. Rendering applies the scale, reflection and rotation around this point. Tests cover non-square images, edge hotspots, rotation, animated presses, opacity and click rings. The motion replay compares 267 sampled positions from earlier development recordings, using the coordinates in [reference.csv](../Tests/reference.csv). No recordings are needed to run it.

Regenerate the artwork on macOS with `./Resources/MakeIcons.sh` and follow the [wizard artwork instructions](../Windows/Setup/README.md#artwork). The wand uses 2.4 seconds of mono 44.1 kHz 16-bit PCM. Regenerate its C++ include with `python3 Resources/PackMagic.py`.

## Packaging

After building the disk image and both installers, run `python3 Tests/Release.py` on the Mac. It mounts the disk image read-only, checks the signed app against the local build, verifies the wand audio and executable versions, and creates an allowlisted source archive and a SHA-256 manifest. Verify the Windows payloads separately with `python3 Windows/Setup/build.py --verify-only`.

Publish the DMG and the two Setup executables with the matching Git tag. GitHub supplies source archives for the tag. The build scripts do not upload anything.
