"""Delete known generated build paths only, after path and tracked-file checks."""
import argparse
from pathlib import Path
import shutil
import subprocess
import stat

ROOT = Path(__file__).resolve().parents[1]


def assert_no_active_builds():
    for architecture in ('x64','x86'):
        path=ROOT/'build'/architecture/'_Build/.build.lock'
        if path.exists():
            try:
                with path.open('ab'): pass
            except PermissionError as error:
                raise RuntimeError(f'An active {architecture} build owns the output directory; cleanup was not started.') from error


def remove_generated(relative):
    path = ROOT / relative
    if not path.exists():
        return
    resolved = path.resolve()
    expected = ROOT.resolve() / relative
    if resolved != expected or not resolved.is_relative_to(ROOT.resolve()):
        raise RuntimeError(f'Refusing redirected/outside cleanup path: {path}')
    tracked = subprocess.check_output(['git', '-C', str(ROOT), 'ls-files', '--', relative])
    if tracked.strip():
        raise RuntimeError(f'Refusing to delete tracked source: {path}')
    print(f'Removing generated path: {path}', flush=True)
    if path.is_dir():
        def writable_retry(function, filename, error):
            candidate = Path(filename)
            if not isinstance(error, PermissionError) or not candidate.resolve().is_relative_to(resolved):
                raise error
            candidate.chmod(stat.S_IREAD | stat.S_IWRITE)
            function(filename)
        shutil.rmtree(path, onexc=writable_retry)
    else:
        path.unlink()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--include-ide', action='store_true')
    args = parser.parse_args()
    assert_no_active_builds()
    for relative in ('build', 'build-baseline.log', 'tools/CertificationServer/target', 'compile_commands.json',
                     'project/__pycache__', 'project/tests/__pycache__', 'tools/__pycache__'):
        remove_generated(relative)
    if args.include_ide:
        remove_generated('.vs')
    for architecture in ('x64','x86'):
        (ROOT/'build'/architecture).mkdir(parents=True,exist_ok=True)
    print('Cleanup complete. Source, toolchains, private configuration and sibling game files were preserved.')


if __name__ == '__main__':
    main()
