"""Apply native x64 and explicit x86 baseline configurations to the generated IDE files."""
from pathlib import Path
import re
from layout import product_relative

ROOT = Path(__file__).resolve().parents[1]


def write(path, text):
    path.write_text(text,encoding='utf-8-sig',newline='\r\n')


def configure_native():
    for path in (ROOT/'ide').glob('*.vcxproj'):
        text=path.read_text(encoding='utf-8-sig')
        text=text.replace('build.cmd, which puts the portable VC++ 2005 SP1 toolchain on PATH first.',
                          'the unified root build entry point for the selected architecture.')
        configurations='  <ItemGroup Label="ProjectConfigurations">\n'
        for platform in ('x64','Win32'):
            for configuration in ('Fast','Release'):
                configurations+=f'    <ProjectConfiguration Include="{configuration}|{platform}">\n      <Configuration>{configuration}</Configuration>\n      <Platform>{platform}</Platform>\n    </ProjectConfiguration>\n'
        configurations+='  </ItemGroup>'
        text=re.sub(r'  <ItemGroup Label="ProjectConfigurations">.*?</ItemGroup>',lambda _:configurations,text,flags=re.S)
        groups=list(re.finditer(r'  <PropertyGroup Condition="\x27\$\(Configuration\)\|\$\(Platform\)\x27==\x27(Release|Debug)\|Win32\x27">.*?</PropertyGroup>',text,re.S))
        replacements=[]
        for match in groups:
            old=match.group(0)
            configuration='Fast' if match.group(1)=='Debug' else 'Release'
            target_match=re.search(r'<NMakeBuildCommandLine>.*?\b([a-z_]+)</NMakeBuildCommandLine>',old)
            target=target_match.group(1) if target_match else None
            if path.stem=='CertificationServer': target='certification'
            blocks=[]
            for platform,architecture in [('x64','x64'),('Win32','x86')]:
                block=old.replace(f'{match.group(1)}|Win32',f'{configuration}|{platform}')
                output=f'build\\{architecture}'
                cache=output+'\\_Build'
                if path.stem=='CertificationServer':
                    executable=f'$(RepoRoot){output}\\Certificate\\CertificationServer.exe'
                else:
                    output_match=re.search(r'<NMakeOutput>.*?\\bin\\(.*?)</NMakeOutput>',old)
                    executable=f'$(RepoRoot){output}\\{product_relative(output_match.group(1))}' if output_match else ''
                directory=executable.rsplit('\\',1)[0] if executable else f'$(RepoRoot){cache}'
                values={'OutDir':directory+'\\',
                        'IntDir':f'$(RepoRoot){cache}\\obj\\ide\\$(ProjectName)\\',
                        'NMakeOutput':executable,
                        'LocalDebuggerCommand':executable,
                        'LocalDebuggerWorkingDirectory':directory}
                if target:
                    command=f'$(OpenVsroBuild) -Architecture {architecture} -Configuration {configuration} -Target {target}'
                    values.update(NMakeBuildCommandLine=command,NMakeReBuildCommandLine=command+' -Rebuild',
                                  NMakeCleanCommandLine='$(OpenVsroBuild) -CleanOnly')
                for tag,value in values.items():
                    block=re.sub(f'<{tag}>.*?</{tag}>',lambda _,tag=tag,value=value:f'<{tag}>{value}</{tag}>',block,flags=re.S)
                if architecture=='x64':
                    block=block.replace('$(OpenVsroDefines)','WIN32;NDEBUG;_WIN64;_WINDOWS;_WIN32_WINNT=0x0601;WIN32_LEAN_AND_MEAN;_ITERATOR_DEBUG_LEVEL=0')
                blocks.append(block)
            replacements.append((match.start(),match.end(),'\n'.join(blocks)))
        for start,end,value in reversed(replacements): text=text[:start]+value+text[end:]
        text=text.replace('<PlatformToolset>$(DefaultPlatformToolset)</PlatformToolset>',
                          '<PlatformToolset Condition="\x27$(Platform)\x27==\x27x64\x27">v143</PlatformToolset>\n    <PlatformToolset Condition="\x27$(Platform)\x27==\x27Win32\x27">$(DefaultPlatformToolset)</PlatformToolset>')
        write(path,text)
    path=ROOT/'ide/OpenVSRO.props'
    text=path.read_text(encoding='utf-8-sig')
    match=re.search(r'<OpenVsroIncludes>(.*?)</OpenVsroIncludes>',text)
    native=';'.join(item for item in match.group(1).split(';') if 'msvc8sp1' not in item)
    text=text.replace(match.group(0),f'<OpenVsroIncludes Condition="\x27$(Platform)\x27==\x27x64\x27">{native}</OpenVsroIncludes>\n    <OpenVsroIncludes Condition="\x27$(Platform)\x27==\x27Win32\x27">{match.group(1)}</OpenVsroIncludes>')
    write(path,text)
    path=ROOT/'OpenVSRO.sln'
    text=path.read_text(encoding='utf-8-sig').replace('Debug|','Fast|')
    def expand(match):
        body=match.group(2)
        return match.group(1)+body.replace('|Win32','|x64')+body+match.group(3)
    text=re.sub(r'(\tGlobalSection\((?:SolutionConfigurationPlatforms|ProjectConfigurationPlatforms)\) = (?:preSolution|postSolution)\n)(.*?)(\tEndGlobalSection)',expand,text,flags=re.S)
    # Fast AMD64 appears first in the solution platform/configuration selector.
    text=text.replace('\t\tRelease|x64 = Release|x64\n\t\tFast|x64 = Fast|x64',
                      '\t\tFast|x64 = Fast|x64\n\t\tRelease|x64 = Release|x64')
    write(path,text)


if __name__=='__main__': configure_native()
