"""Generate one architecture-specific graph from the upstream source lists."""
import argparse
import importlib.util
import os
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('upstream_ninja', ROOT / 'tools/gen_ninja.py')
backend = importlib.util.module_from_spec(spec)
spec.loader.exec_module(backend)
BaseBuilder = backend.Builder


class NativeBuilder(BaseBuilder):
    architecture = 'x64'

    def compiler(self, flags, obj, folders=None):
        if self.architecture == 'x64':
            flags = [f for f in flags if f not in ('/D_WIN32_WINNT=0x0500', '/wd4244', '/wd4267', '/IThirdParty\\DirectX\\DX90\\Include')]
            flags.insert(0, '/Itoolchain\\d3dx\\build\\native\\include')
            flags += ['/D_WIN32_WINNT=0x0601', '/D_ITERATOR_DEBUG_LEVEL=0',
                      '/D_SILENCE_STDEXT_HASH_DEPRECATION_WARNINGS', '/we4302', '/we4311', '/we4312']
        return super().compiler(flags, obj, folders)

    def link(self, path, flags, inputs, **kwargs):
        if self.architecture == 'x64':
            flags = [f.replace('@@QAE@', '@@QEAA@') if f.startswith('/INCLUDE:') else f for f in flags]
        flags = list(flags) + ['/MACHINE:' + ('X64' if self.architecture == 'x64' else 'X86')]
        return super().link(path, flags, inputs, **kwargs)


original_load_targets = backend.load_targets


def load_targets():
    module = original_load_targets()
    original_describe = module.describe

    def describe(builder, options):
        original_describe(builder, options)
        resource_dir = r'JMX_ServerFramework\ServerFramework\res'
        resource = builder.out + r'\obj\framework_resources\ServerFrameworkRes.res'
        dependencies = [str(path.relative_to(ROOT)) for path in (ROOT/resource_dir).glob('*')]
        builder.command(resource, dependencies,
                        f'rc /nologo /i{resource_dir} /fo{resource} {resource_dir}\\ServerFrameworkRes.rc', 'RC')
        builder.link(builder.out + r'\bin\ServerFrameworkRes.dll',
                     ['/nologo','/DLL','/NOENTRY'], [resource])
        builder.alias('framework_resources', builder.out + r'\bin\ServerFrameworkRes.dll')
        builder.alias('server_suite', ['servers', 'gameserver', 'smc_all', 'gfxfilemanager', 'framework_resources'])
        builder.alias('client_suite', ['client', 'launcher', 'gfxfilemanager'])
        builder.alias('certification', [])
        builder.alias('certification_tests', [])
        builder.alias('complete', ['server_suite', 'client_suite', 'certification'])
        reviewed_sources = {'CICharactor.cpp','ResourceMgr.cpp','CIFPML.cpp','CIFApprenticeShip.cpp'}
        builder.alias('reviewed_client_objects', [obj for source,obj,_ in builder.compiles
                                                if Path(source).name in reviewed_sources])
        builder.alias('debug_object', [obj for source,obj,_ in builder.compiles
                                      if obj == builder.out + r'\obj\BSLib\BSDebug.obj'])
        compile_test = builder.compiler(
            ['/nologo','/c','/O2','/MT','/EHsc','/Z7','/DNDEBUG','/DWIN32_LEAN_AND_MEAN','/IJMX_Library'],
            builder.out + r'\obj\native_tests')
        objects = compile_test([
            r'project\tests\native_threads.cpp', r'JMX_Library\BSLib\thread\SynchObject.cpp',
            r'JMX_Library\BSLib\thread\SimpleThread.cpp', r'JMX_Library\BSLib\thread\ServiceObject.cpp'])
        executable = builder.out + r'\tests\native_threads.exe'
        builder.link(executable, ['/nologo','/SUBSYSTEM:CONSOLE'], objects + ['kernel32.lib'])
        builder.alias('native_tests', executable)

    module.describe = describe
    return module


backend.load_targets = load_targets
backend.Builder = NativeBuilder


def generate(architecture='x64', configuration='Fast', options=()):
    os.chdir(ROOT)
    NativeBuilder.architecture = architecture
    out = rf'build\{architecture}'
    macros = list(options) + [('FAST', '1' if configuration == 'Fast' else None), ('OUT', out)]
    graph = backend.generate(macros)
    manifest = ROOT / graph.out / 'build.ninja'
    text = manifest.read_text(encoding='latin-1')
    command = f'python -I -B project\\build_graph.py --architecture {architecture} --configuration {configuration}'
    for name, value in options:
        command += ' --option ' + subprocess.list2cmdline([f'{name}={value}'])
    text = re.sub(r'(?m)^  command = python -I tools\\gen_ninja.py.*$', lambda _: '  command = ' + command, text)
    text = text.replace('build.ninja: regen targets.py tools\\gen_ninja.py',
                        'build.ninja: regen targets.py tools\\gen_ninja.py project\\build_graph.py')
    manifest.write_text(text, encoding='latin-1', newline='\n')
    return graph


def binary_outputs(graph, targets):
    found = set()
    def visit(name):
        if name in graph.aliases:
            for child in graph.aliases[name]:
                visit(child)
        elif Path(name).suffix.lower() in ('.exe', '.dll'):
            found.add(name)
    for target in targets:
        visit(target)
    return sorted(found)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--architecture', choices=['x64','x86'], default='x64')
    parser.add_argument('--configuration', choices=['Fast','Release'], default='Fast')
    parser.add_argument('--option', action='append', default=[])
    args = parser.parse_args()
    generate(args.architecture, args.configuration, [item.split('=',1) for item in args.option])
