"""Build portable Pointly executables on Windows or a cross-compilation host."""
import argparse
import os
import re
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import zipfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
OUT = ROOT / 'dist'
ZIG = os.environ.get('ZIG') or shutil.which('zig')
Z = [str(Path(ZIG).resolve())] if ZIG else [sys.executable, '-m', 'ziglang']
RC = [str(Path(os.environ['RESOURCE_TOOL']).resolve()), 'rc'] if os.environ.get('RESOURCE_TOOL') else [*Z, 'rc']
LIBS = ['-luser32', '-lgdi32', '-lgdiplus', '-lshell32', '-ladvapi32',
        '-lwinmm', '-lole32', '-lcomdlg32', '-lversion', '-lshcore', '-lwtsapi32', '-lwinhttp', '-lbcrypt']


def run(*args):
    subprocess.run(args, check=True, cwd=HERE)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--arch', choices=['x64', 'ARM64', 'both'], default='both')
    parser.add_argument('--test', action='store_true', help='Run Windows rendering smoke test after build')
    args = parser.parse_args()
    if args.test and os.name != 'nt':
        parser.error('--test requires Windows')
    # Use the same version as Setup and the Windows VERSIONINFO resource.
    rc = (HERE / 'Pointly.rc').read_text(encoding='utf-8-sig')
    version = re.search(r'(?m)^PRODUCTVERSION\s+(\d+),(\d+),(\d+),0\s*$', rc)
    if not version:
        parser.error('Expected PRODUCTVERSION major,minor,patch,0 in Pointly.rc')
    major, minor, patch = version.groups()
    version_flags = [f'-DPOINTLY_VERSION="{major}.{minor}.{patch}"',
                     f'-DPOINTLY_MAJOR={major}', f'-DPOINTLY_MINOR={minor}', f'-DPOINTLY_PATCH={patch}']
    OUT.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='pointly-') as temp:
        res = Path(temp) / 'app.res'
        run(*RC, '/fo', res, 'Pointly.rc')
        for arch in (['x64', 'ARM64'] if args.arch == 'both' else [args.arch]):
            target = {'x64': 'x86_64', 'ARM64': 'aarch64'}[arch] + '-windows-gnu'
            binary = OUT / f'Pointly-Windows-{arch}.exe'
            run(*Z, 'c++', '-target', target, '-std=c++17', '-O2', '-s',
                '-Wall', '-Wextra', '-DUNICODE', '-D_UNICODE', '-DNOMINMAX', *version_flags,
                '-fno-exceptions', '-fno-rtti', '-Wl,--subsystem,windows', '-municode',
                'Main.cpp', res, '-o', binary, *LIBS)
            if args.test:
                run(binary, '--self-test')
            with zipfile.ZipFile(binary.with_suffix('.zip'), 'w', zipfile.ZIP_DEFLATED) as z:
                z.write(binary, 'Pointly.exe')
                z.write(HERE / 'QuickStart.txt', 'QuickStart.txt')
            print('Built', binary)


if __name__ == '__main__':
    main()
