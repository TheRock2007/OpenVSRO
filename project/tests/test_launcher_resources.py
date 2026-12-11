"""Inspect the built launcher's resources without executing its entry point."""
import argparse
import ctypes
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'project'))
from verify_pe import machine


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--architecture', choices=['x86', 'x64'], required=True)
    args = parser.parse_args()
    executable = ROOT / 'build' / args.architecture / 'Client/Silkroad.exe'
    expected = 0x8664 if args.architecture == 'x64' else 0x14C
    assert machine(executable) == expected, 'Launcher machine does not match the requested architecture'
    kernel = ctypes.WinDLL('kernel32', use_last_error=True)
    kernel.LoadLibraryExW.argtypes = [ctypes.c_wchar_p, ctypes.c_void_p, ctypes.c_uint32]
    kernel.LoadLibraryExW.restype = ctypes.c_void_p
    kernel.FindResourceW.argtypes = [ctypes.c_void_p, ctypes.c_void_p, ctypes.c_void_p]
    kernel.FindResourceW.restype = ctypes.c_void_p
    kernel.SizeofResource.argtypes = [ctypes.c_void_p, ctypes.c_void_p]
    kernel.SizeofResource.restype = ctypes.c_uint32
    kernel.FreeLibrary.argtypes = [ctypes.c_void_p]
    kernel.FreeLibrary.restype = ctypes.c_int
    # DATAFILE_EXCLUSIVE | IMAGE_RESOURCE: inspect either architecture without running code.
    module = kernel.LoadLibraryExW(str(executable), None, 0x60)
    if not module:
        raise ctypes.WinError(ctypes.get_last_error())
    try:
        resources = [(5, value) for value in (102, 156, 172, 176, 194, 197, 198)] + [(14, 128)]
        for kind, identifier in resources:
            resource = kernel.FindResourceW(module, identifier, kind)
            if not resource or not kernel.SizeofResource(module, resource):
                raise RuntimeError(f'Missing launcher resource: type={kind}, id={identifier}')
    finally:
        kernel.FreeLibrary(module)
    print(f'PASS: {args.architecture} launcher machine, seven dialogs and main icon; no application code executed')


if __name__ == '__main__':
    main()
