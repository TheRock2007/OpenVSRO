"""Read PE COFF machine fields, without loading or executing server programs."""
import argparse
from pathlib import Path
import struct


def machine(path):
    with path.open('rb') as stream:
        if stream.read(2) != b'MZ':
            raise ValueError(f'{path}: missing DOS header')
        stream.seek(0x3C)
        offset, = struct.unpack('<I', stream.read(4))
        stream.seek(offset)
        if stream.read(4) != b'PE\0\0':
            raise ValueError(f'{path}: missing PE header')
        return struct.unpack('<H', stream.read(2))[0]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--architecture', choices=['x86', 'x64'], required=True)
    parser.add_argument('--directory', type=Path, required=True)
    args = parser.parse_args()
    files = sorted(p for p in args.directory.rglob('*') if p.suffix.lower() in ('.exe', '.dll'))
    if not files:
        parser.error(f'No executables found in {args.directory}')
    expected = {'x86': 0x14C, 'x64': 0x8664}[args.architecture]
    failed = False
    for file in files:
        actual = machine(file)
        valid = actual == expected
        print(f'{"OK" if valid else "FAIL"} {file}: machine=0x{actual:04X}')
        failed |= not valid
    return int(failed)


if __name__ == '__main__':
    raise SystemExit(main())
