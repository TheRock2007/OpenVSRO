"""Prepare the pinned official AMD64 ATL/MFC packages for the v143 compiler."""
from pathlib import Path
import hashlib
import json
import shutil
import urllib.request
import zipfile

ROOT = Path(__file__).resolve().parents[1]
VERSION = '14.44.35207'
PREFIX = f'Contents/VC/Tools/MSVC/{VERSION}/atlmfc/'


def main():
    packages = json.loads((ROOT / 'project/mfc-packages.json').read_text())
    cache = ROOT / 'toolchain/packages'
    destination = ROOT / 'toolchain/atlmfc' / VERSION
    cache.mkdir(parents=True, exist_ok=True)
    destination.mkdir(parents=True, exist_ok=True)
    for package in packages:
        archive = cache / package['fileName']
        if not archive.exists():
            print('Downloading ' + package['id'], flush=True)
            partial = archive.with_suffix(archive.suffix + '.partial')
            with urllib.request.urlopen(package['url'], timeout=30) as response:
                with partial.open('wb') as output:
                    shutil.copyfileobj(response, output)
            if hashlib.sha256(partial.read_bytes()).hexdigest() != package['sha256']:
                raise RuntimeError('ATL/MFC package SHA256 mismatch: ' + package['id'])
            partial.replace(archive)
        if hashlib.sha256(archive.read_bytes()).hexdigest() != package['sha256']:
            raise RuntimeError('ATL/MFC cache SHA256 mismatch: ' + package['id'])
        with zipfile.ZipFile(archive) as contents:
            for member in contents.infolist():
                if not member.filename.startswith(PREFIX) or member.is_dir():
                    continue
                relative = member.filename[len(PREFIX):]
                target = (destination / relative).resolve()
                if not target.is_relative_to(destination.resolve()):
                    raise RuntimeError('ATL/MFC package path escapes its destination')
                target.parent.mkdir(parents=True, exist_ok=True)
                with contents.open(member) as source, target.open('wb') as output:
                    shutil.copyfileobj(source, output)
    for name in ('include/afxwin.h', 'include/atlbase.h', 'lib/x64/nafxcw.lib'):
        if not (destination / name).is_file():
            raise RuntimeError('Required ATL/MFC file is missing: ' + name)
    print('Prepared verified official ATL/MFC headers and AMD64 libraries for MSVC ' + VERSION)


if __name__ == '__main__':
    main()
