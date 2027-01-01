"""Prepare and verify a local release. No GitHub credentials are needed."""
from pathlib import Path
import hashlib
import plistlib
import subprocess
import tempfile
import wave
import zipfile

root = Path(__file__).resolve().parents[1]
version = plistlib.loads((root / 'Mac/Info.plist').read_bytes())['CFBundleShortVersionString']
out = root / 'dist'
out.mkdir(exist_ok=True)
with wave.open(str(root / 'Resources/Magic.wav'), 'rb') as audio:
    if (audio.getnchannels(), audio.getsampwidth(), audio.getframerate(), audio.getnframes()) != (1, 2, 44100, 105840):
        raise ValueError('Invalid wand sample')
    recording = audio.readframes(audio.getnframes())

def verify_assets(data, target, expected):
    if data.count(recording) != expected:
        raise ValueError(f'Rebuild {target} with the current wand sample')
    print('Verified sound and executable for', target)

disk = out / 'Pointly-macOS.dmg'
subprocess.run(['hdiutil', 'verify', '-quiet', disk], check=True)
with tempfile.TemporaryDirectory() as tmp:
    mount = Path(tmp) / 'disk'
    subprocess.run(['hdiutil', 'attach', '-readonly', '-nobrowse', '-quiet', '-mountpoint', mount, disk], check=True)
    try:
        app = mount / 'Pointly.app'
        subprocess.run(['codesign', '--verify', '--strict', '--deep', app], check=True)
        if not (mount / 'Applications').is_symlink() or (mount / 'Applications').readlink() != Path('/Applications'):
            raise ValueError('Missing Applications link')
        for name in ('.background.tiff', '.DS_Store', '.VolumeIcon.icns'):
            if not (mount / name).is_file():
                raise ValueError('Incomplete Finder layout')
        executable = (app / 'Contents/MacOS/Pointly').read_bytes()
        if executable != (out / 'Pointly.app/Contents/MacOS/Pointly').read_bytes():
            raise ValueError('Rebuild the Mac disk image before packaging')
        verify_assets(executable, 'macOS', 2)
        info = plistlib.loads((app / 'Contents/Info.plist').read_bytes())
        if info['CFBundleShortVersionString'] != version:
            raise ValueError('Outdated Mac app')
        if (app / 'Contents/Resources/Pointly.icns').read_bytes() != (root / 'Resources/Pointly.icns').read_bytes():
            raise ValueError('Outdated Mac icon')
    finally:
        subprocess.run(['hdiutil', 'detach', '-quiet', mount], check=True)
for target in ('x64', 'ARM64'):
    binary = out / f'Pointly-Windows-{target}.exe'
    verify_assets(binary.read_bytes(), target, 1)
    with zipfile.ZipFile(binary.with_suffix('.zip')) as portable:
        if portable.read('Pointly.exe') != binary.read_bytes():
            raise ValueError('Rebuild portable ZIP for ' + target)
        if portable.read('QuickStart.txt') != (root/'Windows/QuickStart.txt').read_bytes():
            raise ValueError('Rebuild portable instructions for ' + target)
    for exe in [binary, out / f'Pointly-Setup-{target}.exe']:
        data = exe.read_bytes()
        if not data.startswith(b'MZ') or version.encode('utf-16le') not in data:
            raise ValueError('Missing or outdated executable ' + str(exe))

# Limit the source archive to distributable files, even on a development Mac
# with private screenshots and previous versions in the build directory.
patterns = ['.gitattributes', '.gitignore', 'Build.command', 'README.md', 'Docs/*.md', 'Docs/Custom-PNG.png', 'Docs/Pointer-Demo.webp',
            'Core/*.hpp', 'Mac/*.swift', 'Mac/Bridge.h', 'Mac/Bridge.cpp', 'Mac/Info.plist',
            'Mac/DMG/build.py', 'Mac/DMG/DiskArtwork.swift',
            'Resources/Icon.mm', 'Resources/MakeIcons.sh', 'Resources/Magic.wav', 'Resources/PackMagic.py',
            'Resources/Pointly.png', 'Resources/Pointly.icns', 'Resources/Pointly.ico', 'Resources/Sample.png',
            'Windows/*.hpp', 'Windows/*.cpp', 'Windows/*.rc', 'Windows/*.manifest', 'Windows/*.txt',
            'Windows/*.md', 'Windows/build.py', 'Windows/Setup/*.py', 'Windows/Setup/*.cpp',
            'Windows/Setup/*.bmp', 'Windows/Setup/*.nsi', 'Windows/Setup/*.ps1', 'Windows/Setup/*.md',
            'Tests/*.command', 'Tests/*.swift', 'Tests/*.cpp', 'Tests/*.mm', 'Tests/Release.py', 'Tests/reference.csv']
inputs = sorted({file for pattern in patterns for file in root.glob(pattern)})
source = out / 'Pointly-Source.zip'
with zipfile.ZipFile(source, 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as package:
    for file in inputs:
        if file.is_symlink() or not file.is_file():
            raise ValueError('Unexpected entry ' + str(file))
        package.write(file, Path('Pointly') / file.relative_to(root))
print('Source files:', len(inputs))

with zipfile.ZipFile(source) as archive:
    if archive.testzip():
        raise ValueError('Invalid source archive')
pieces = [disk, out / 'Pointly-Setup-x64.exe', out / 'Pointly-Setup-ARM64.exe']
lines = [hashlib.sha256(file.read_bytes()).hexdigest() + '  ' + file.name for file in pieces]
(out / 'SHA256SUMS.txt').write_text('\n'.join(lines) + '\n', encoding='ascii')
print('\n'.join(lines))
