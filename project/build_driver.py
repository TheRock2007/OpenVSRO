"""Execute, inventory and verify the selected complete build graph."""
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import time

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
sys.path.insert(0, str(HERE))
from build_graph import generate, binary_outputs, backend
from verify_pe import machine


def build(request):
    architecture, configuration = request['architecture'], request['configuration']
    if architecture not in ('x64','x86') or configuration not in ('Fast','Release'):
        raise ValueError('Invalid build configuration.')
    if architecture == 'x64' and os.environ.get('VSCMD_ARG_TGT_ARCH','').lower() != 'x64':
        raise RuntimeError('AMD64 compiler environment was not initialized.')
    out = ROOT / 'build' / architecture
    if out.resolve() != ROOT.resolve() / 'build' / architecture:
        raise RuntimeError('Build output is redirected outside its expected directory.')
    options = [item.split('=',1) for item in request.get('options',[])]
    if any(name in ('OUT','FAST') for name, _ in options):
        raise ValueError('Output and configuration cannot be overridden by build options.')
    if architecture == 'x64' and not any(name == 'DXSDK_LIB' for name,_ in options):
        options.append(('DXSDK_LIB',r'toolchain\dx9\x64'))
    graph = generate(architecture, configuration, options)
    targets = request['targets']
    for target in targets:
        if target not in graph.aliases:
            raise ValueError(f'Unknown target: {target}. Available: {", ".join(sorted(graph.aliases))}')
    expected = binary_outputs(graph, targets)
    if request['rebuild']:
        status = subprocess.call([str(ROOT/backend.NINJA),'-f',str(out/'build.ninja'),'-t','clean']+targets,cwd=ROOT)
        if status: return status, expected, []
    command = [str(ROOT / backend.NINJA), '-f', str(out/'build.ninja'), '-j', str(request['jobs'])] + targets
    status = subprocess.call(command, cwd=ROOT)
    if status:
        return status, expected, []
    if any(target in targets for target in ('complete','certification','certification_tests')):
        cargo = shutil.which('cargo')
        if not cargo:
            raise RuntimeError('CertificationServer requires Rust/cargo; no cargo executable was found.')
        triple = {'x64':'x86_64-pc-windows-msvc','x86':'i686-pc-windows-msvc'}[architecture]
        cargo_out = out / 'cargo'
        testing = 'certification_tests' in targets
        command = [cargo,'test' if testing else 'build','--locked','--manifest-path', str(ROOT/'tools/CertificationServer/Cargo.toml'),
                   '--target',triple,'--target-dir',str(cargo_out),'--jobs',str(request['jobs'])]
        if configuration == 'Release': command.append('--release')
        status = subprocess.call(command, cwd=ROOT)
        if status: return status, expected, []
        if not testing:
            profile = 'release' if configuration == 'Release' else 'debug'
            destination = out / 'bin/CertificationServer.exe'
            destination.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(cargo_out/triple/profile/'CertificationServer.exe', destination)
            expected.append(str(destination.relative_to(ROOT)))
    if architecture == 'x64' and any(target in targets for target in ('complete','client_suite','client','launcher')):
        for name in ('D3DX9_43.dll','D3DCompiler_43.dll'):
            destination=out/'bin'/name
            shutil.copy2(ROOT/'toolchain/d3dx/build/native/release/bin/x64'/name,destination)
            expected.append(str(destination.relative_to(ROOT)))
    expected_machine = {'x64':0x8664,'x86':0x14C}[architecture]
    verified = []
    for relative in expected:
        path = ROOT / relative
        if not path.is_file(): raise RuntimeError(f'Required output is missing: {relative}')
        actual = machine(path)
        print(f'{"OK" if actual == expected_machine else "FAIL"} {relative}: machine=0x{actual:04X}', flush=True)
        if actual != expected_machine: raise RuntimeError(f'Wrong architecture: {relative}')
        verified.append({'path':relative,'machine':f'0x{actual:04X}'})
    private=ROOT/'runtime'/architecture
    if expected and private.exists():
        (out/'bin').mkdir(exist_ok=True)
        if (private/'Server.cfg').exists(): shutil.copy2(private/'Server.cfg',out/'bin/Server.cfg')
        for config in (private/'SMC').glob('*.cfg'): shutil.copy2(config,out/'bin'/config.name)
        if (private/'Config/Certification.xml').exists():
            (out/'bin/Config').mkdir(exist_ok=True)
            shutil.copy2(private/'Config/Certification.xml',out/'bin/Config/Certification.xml')
    if 'native_tests' in targets:
        status = subprocess.call([str(out/'tests/native_threads.exe')], cwd=ROOT)
    return status, expected, verified


def main():
    request = json.loads(Path(sys.argv[1]).read_text(encoding='utf-8-sig'))
    report = dict(request, started=time.time(), success=False, outputs=[], error=None,
                  compiler=shutil.which('cl'), msvc_version=os.environ.get('VCToolsVersion'),
                  windows_sdk=os.environ.get('WindowsSDKVersion'))
    status = 1
    try:
        status, expected, verified = build(request)
        report.update(success=status == 0, expected_outputs=expected, outputs=verified, exit_code=status)
    except Exception as error:
        report['error'] = str(error)
        print(f'Build error: {error}', file=sys.stderr)
    finally:
        report['finished'] = time.time()
        directory = ROOT/'build'/request['architecture']/'reports'
        directory.mkdir(parents=True, exist_ok=True)
        label = '-'.join(request['targets'])
        path = directory/f"{request['configuration']}-{label}.json"
        path.write_text(json.dumps(report,indent=2),encoding='utf-8')
        print(f'Build report: {path}',flush=True)
    return status


if __name__ == '__main__':
    raise SystemExit(main())
