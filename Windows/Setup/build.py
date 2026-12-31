"""Build Pointly's per-user Windows installers from the two portable EXEs."""
import argparse
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import tempfile


HERE = Path(__file__).resolve().parent
DIST = HERE.parents[1] / 'dist'
MACHINES = {'x64': 0x8664, 'ARM64': 0xaa64}


def tool(variable, commands, defaults):
    override = os.environ.get(variable)
    if override:
        return str(Path(override).resolve())
    for name in commands:
        exe = shutil.which(name)
        if exe:
            return exe
    for key in ('ProgramFiles', 'ProgramFiles(x86)'):
        if os.environ.get(key):
            for parts in defaults:
                path = Path(os.environ[key]).joinpath(*parts)
                if path.is_file():
                    return str(path)
    raise SystemExit(f'Install {commands[0]} or set {variable} to its executable path.')


def version():
    text = (HERE.parent / 'Pointly.rc').read_text(encoding='utf-8-sig')
    match = re.search(r'(?m)^PRODUCTVERSION\s+(\d+),(\d+),(\d+),0\s*$', text)
    if not match:
        raise ValueError('Expected PRODUCTVERSION major,minor,patch,0 in Pointly.rc')
    return '.'.join(match.groups())


def check_exe(path, machine, release, setup=False):
    data = path.read_bytes()
    if data[:2] != b'MZ':
        raise ValueError(f'{path} is not a Windows executable')
    pe, = struct.unpack_from('<I', data, 0x3c)
    if data[pe:pe+6] != b'PE\0\0' + struct.pack('<H', machine):
        raise ValueError(f'Unexpected machine type in {path}')
    # VS_VERSION_INFO starts on a DWORD boundary with a six-byte header.
    # Its VS_FIXEDFILEINFO structure follows the aligned, terminated key.
    key = 'VS_VERSION_INFO\0'.encode('utf-16le')
    start = data.index(key)
    offset = (start + len(key) + 3) & ~3
    signature, _, ms, ls = struct.unpack_from('<IIII', data, offset)
    actual = f'{ms >> 16}.{ms & 65535}.{ls >> 16}'
    if signature != 0xfeef04bd or release != actual or (ls & 65535):
        raise ValueError(f'{path} has version {actual}, expected {release}. Rebuild it first.')
    if 'Pointly\0'.encode('utf-16le') not in data:
        raise ValueError(f'Pointly product name missing from {path}')
    if setup:
        for tag in [b'NullsoftInst', b'level="asInvoker"', b'<dpiAware',
                    'A7MAD\0'.encode('utf-16le')]:
            if tag not in data:
                raise ValueError(f'Setup metadata missing {tag!r} in {path}')


def verify(extractor, installer, payload, scratch, release):
    output = scratch / 'extracted'
    subprocess.run([extractor, 'x', '-y', '-bso0', '-o' + str(output), str(installer)], check=True)
    if (output / 'Pointly.new.exe').read_bytes() != payload.read_bytes():
        raise ValueError(f'Installer contains a different {payload.name}')
    check_exe(output / 'Uninstall.new.exe', 0x14c, release, setup=True)
    print(f'Verified {installer.name} payload and uninstaller.')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--arch', choices=[*MACHINES, 'both'], default='both')
    options = parser.add_mutually_exclusive_group()
    options.add_argument('--verify', action='store_true', help='Verify payloads with 7-Zip after build')
    options.add_argument('--verify-only', action='store_true', help='Check existing installers using 7-Zip')
    args = parser.parse_args()
    compiler = None if args.verify_only else tool('MAKENSIS', ['makensis'], [('NSIS', 'makensis.exe')])
    extractor = None
    if args.verify or args.verify_only:
        extractor = tool('SEVENZIP', ['7zz', '7z'], [('7-Zip', '7z.exe')])
    release = version()
    for arch in (MACHINES if args.arch == 'both' else [args.arch]):
        payload = DIST / f'Pointly-Windows-{arch}.exe'
        target = DIST / f'Pointly-Setup-{arch}.exe'
        if not payload.exists():
            raise SystemExit(f'Build {payload.name} with Windows/build.py first.')
        check_exe(payload, MACHINES[arch], release)
        with tempfile.TemporaryDirectory(dir=DIST, prefix='.setup-') as temp:
            scratch = Path(temp)
            result = target if args.verify_only else scratch / target.name
            if compiler:
                prefix = '/' if os.name == 'nt' else '-'
                flags = ['V2', 'WX', 'NOCD', 'DARCH=' + arch, 'DVERSION=' + release,
                         'DOUTPUT=' + str(result)]
                subprocess.run([compiler, *(prefix + flag for flag in flags), 'Pointly.nsi'],
                               cwd=HERE, check=True)
            # NSIS uses a standard x86 Unicode bootstrap on both platforms.
            check_exe(result, 0x14c, release, setup=True)
            if extractor:
                verify(extractor, result, payload, scratch, release)
            if compiler:
                result.replace(target)
                print(f'Built {target} ({release})')


if __name__ == '__main__':
    main()

