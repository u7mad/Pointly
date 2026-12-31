"""Build a read-only, uncompressed Universal 2 disk image with a Retina background."""
import subprocess
import tempfile
from pathlib import Path

import dmgbuild

here = Path(__file__).resolve().parent
dist = here.parents[1] / 'dist'
app = dist / 'Pointly.app'
target = dist / 'Pointly-macOS.dmg'
subprocess.run(['codesign', '--verify', '--strict', '--deep', app], check=True)
if set(subprocess.check_output(['lipo', '-archs', app / 'Contents/MacOS/Pointly']).split()) != {b'arm64', b'x86_64'}:
    raise ValueError('Build both architectures before packaging')

with tempfile.TemporaryDirectory(dir=dist, prefix='.dmg-') as directory:
    work = Path(directory)
    subprocess.run(['xcrun', 'swift', here / 'DiskArtwork.swift', work], check=True)
    if not all((work / file).is_file() for file in ('background.png', 'background@2x.png')):
        raise ValueError('Missing disk artwork')
    image = work / target.name
    dmgbuild.build_dmg(str(image), 'Pointly', settings={
        'files': [str(app)],
        'symlinks': {'Applications': '/Applications'},
        'format': 'UDRO',
        'icon': str(app / 'Contents/Resources/Pointly.icns'),
        'background': str(work / 'background.png'),
        'window_rect': ((180, 135), (680, 492)),
        'icon_locations': {app.name: (175, 215), 'Applications': (505, 215)},
        'icon_size': 104,
        'text_size': 13,
    })
    subprocess.run(['hdiutil', 'verify', '-quiet', image], check=True)
    image.replace(target)
    print('Created', target)
