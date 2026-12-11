"""Generate a reproducible inventory of potential x64 migration work.

Text matches are review candidates, not proof that a line is incorrect.
Never changes source code or disables layout/protocol assertions.
"""
import argparse
import json
from pathlib import Path
import re
import subprocess
from verify_pe import machine

ROOT = Path(__file__).resolve().parents[1]
PATTERNS = {
    'layout_assertion': re.compile(r'\b(?:C_ASSERT|static_assert)\s*\('),
    'inline_assembly': re.compile(r'\b(?:__asm|_asm)\b|__declspec\s*\(\s*naked\s*\)'),
    'pointer_to_32bit_candidate': re.compile(
        r'(?:reinterpret_cast|static_cast)\s*<\s*(?:DWORD|UINT|int|unsigned(?:\s+int)?|long)\s*>|'
        r'\(\s*(?:DWORD|UINT)\s*\)\s*\w+'),
    'raw_offset_candidate': re.compile(r'(?:reinterpret_cast\s*<\s*(?:char|BYTE|unsigned char)\s*\*|\(\s*(?:BYTE|char)\s*\*\s*\))'),
}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--runtime', type=Path, help='Optional local runtime DLL/EXE directory; never uploaded')
    args = parser.parse_args()
    paths = subprocess.check_output(['git', '-C', str(ROOT), 'ls-files', '-z']).decode().split('\0')
    findings = []
    source_count = 0
    for relative in paths:
        if Path(relative).suffix.lower() not in ('.h', '.cpp', '.c', '.hpp', '.inl'):
            continue
        source_count += 1
        contents = (ROOT / relative).read_text(encoding='utf-8', errors='replace')
        for line_no, line in enumerate(contents.splitlines(), 1):
            for category, pattern in PATTERNS.items():
                if pattern.search(line):
                    findings.append({'category': category, 'file': relative, 'line': line_no,
                                     'text': line.strip()[:240]})
    runtime = []
    if args.runtime:
        for path in sorted(args.runtime.rglob('*')):
            if path.suffix.lower() in ('.exe', '.dll'):
                try:
                    code = machine(path)
                    runtime.append({'file': path.relative_to(args.runtime).as_posix(),
                                    'machine': f'0x{code:04X}',
                                    'architecture': {0x14C: 'x86', 0x8664: 'x64'}.get(code, 'other')})
                except (OSError, ValueError) as error:
                    runtime.append({'file': path.name, 'error': str(error)})
    counts = {category: sum(f['category'] == category for f in findings) for category in PATTERNS}
    report = {'source_files': source_count, 'candidate_counts': counts, 'findings': findings,
              'runtime_binaries': runtime,
              'note': 'Candidates need manual review. Wire/file formats can require fixed 32-bit layouts even on x64.'}
    out = ROOT / 'build/x64/_Build/reports'
    out.mkdir(parents=True, exist_ok=True)
    (out / 'architecture.json').write_text(json.dumps(report, indent=2, ensure_ascii=False), encoding='utf-8')
    lines = ['category\tfile\tline\ttext']
    lines += ['\t'.join(str(f[k]).replace('\t', ' ') for k in ('category','file','line','text')) for f in findings]
    (out / 'architecture.tsv').write_text('\n'.join(lines) + '\n', encoding='utf-8')
    print(json.dumps({'source_files': source_count, 'candidate_counts': counts,
                      'runtime_counts': {a: sum(b.get('architecture') == a for b in runtime) for a in ('x86','x64')},
                      'report': str(out / 'architecture.json')}, indent=2))


if __name__ == '__main__':
    main()
