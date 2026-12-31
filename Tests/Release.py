"""Prepare and verify a local release. No GitHub credentials are needed."""
from pathlib import Path
import hashlib
import plistlib
import shutil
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

with zipfile.ZipFile(out / 'Pointly-macOS.zip') as archive:
    executable = archive.read('Pointly.app/Contents/MacOS/Pointly')
    verify_assets(executable, 'macOS', 2)
    info = plistlib.loads(archive.read('Pointly.app/Contents/Info.plist'))
    if info['CFBundleShortVersionString'] != version:
        raise ValueError('Rebuild the Mac archive before packaging')
    if archive.read('Pointly.app/Contents/Resources/Pointly.icns') != (root/'Resources/Pointly.icns').read_bytes():
        raise ValueError('Outdated Mac icon')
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
patterns = ['.gitignore', 'Build.command', 'README.md', 'Docs/*.md', 'Docs/Custom-PNG.png',
            'Core/*.hpp', 'Core/Magic.inc', 'Mac/*.swift', 'Mac/Bridge.h', 'Mac/Bridge.cpp', 'Mac/Info.plist',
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

shutil.copyfile(root/'Resources/Sample.png', out/'Pointly-Sample.png')
pieces = ['Pointly-macOS.zip', 'Pointly-Windows-x64.zip', 'Pointly-Windows-ARM64.zip',
          'Pointly-Windows-x64.exe', 'Pointly-Windows-ARM64.exe',
          'Pointly-Setup-x64.exe', 'Pointly-Setup-ARM64.exe', source.name,
          'Pointly-Sample.png', 'Pointly-PNG.mp4']
lines = []
for name in pieces:
    file = out / name
    if file.suffix == '.zip':
        with zipfile.ZipFile(file) as z:
            bad = z.testzip()
            if bad:
                raise ValueError('Corrupt entry ' + bad)
    lines.append(hashlib.sha256(file.read_bytes()).hexdigest() + '  ' + name)
manifest = out / 'SHA256SUMS.txt'
manifest.write_text('\n'.join(lines)+'\n', encoding='ascii')
with zipfile.ZipFile(out / f'Pointly-{version}.zip', 'w') as package:
    for name in pieces + [manifest.name]:
        package.write(out / name, Path(f'Pointly {version}') / name)
    package.write(root / 'README.md', f'Pointly {version}/README.md')
print('Assembled', out / f'Pointly-{version}.zip')
