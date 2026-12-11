"""Experimental AMD64 graph using upstream target lists; never changes targets.py.

This is a compiler migration harness, not a claim of x64 runtime compatibility.
Keep layout assertions and compiler errors: they identify real porting work.
"""
import argparse
import importlib.util
import os
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('upstream_ninja', ROOT / 'tools/gen_ninja.py')
backend = importlib.util.module_from_spec(spec)
spec.loader.exec_module(backend)
BaseBuilder = backend.Builder


class X64Builder(BaseBuilder):
    def compiler(self, flags, obj, folders=None):
        flags = [f for f in flags if f not in ('/D_WIN32_WINNT=0x0500', '/wd4244', '/wd4267')]
        flags += ['/D_WIN32_WINNT=0x0601', '/D_SILENCE_STDEXT_HASH_DEPRECATION_WARNINGS',
                  '/we4302', '/we4311', '/we4312']
        return super().compiler(flags, obj, folders)

    def link(self, path, flags, inputs, **kwargs):
        return super().link(path, list(flags) + ['/MACHINE:X64'], inputs, **kwargs)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--build', action='store_true')
    parser.add_argument('--jobs', type=int, default=8, choices=range(1, 65))
    parser.add_argument('targets', nargs='*', default=['servers', 'gameserver'])
    args = parser.parse_args()
    os.chdir(ROOT)
    backend.Builder = X64Builder
    graph = backend.generate([('FAST', '1'), ('OUT', r'build\x64\fast')])
    manifest = ROOT / graph.out / 'build.ninja'
    contents = manifest.read_text(encoding='latin-1')
    contents = contents.replace(
        'python -I tools\\gen_ninja.py FAST=1 OUT=build\\x64\\fast',
        'python -I project\\gen_x64.py')
    contents = contents.replace(
        'build.ninja: regen targets.py tools\\gen_ninja.py',
        'build.ninja: regen targets.py tools\\gen_ninja.py project\\gen_x64.py')
    manifest.write_text(contents, encoding='latin-1', newline='\n')
    if not args.build:
        return 0
    if os.environ.get('VSCMD_ARG_TGT_ARCH', '').lower() != 'x64':
        parser.error('Use Build-Project.ps1; an AMD64 Visual Studio environment is required.')
    unknown = set(args.targets) - set(graph.aliases)
    if unknown:
        parser.error('Unknown targets: ' + ', '.join(sorted(unknown)))
    return subprocess.call([str(ROOT / backend.NINJA), '-f', str(manifest),
                            '-j', str(args.jobs)] + args.targets)


if __name__ == '__main__':
    sys.exit(main())
