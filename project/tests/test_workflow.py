"""Exercise upstream review, clean merge, conflict stop and abort in disposable repositories.

No network or user repositories are changed. Fixtures remain under ignored build/x86/tests.
"""
from pathlib import Path
import shutil
import subprocess
import uuid

ROOT = Path(__file__).resolve().parents[2]


def run(cwd, *args, ok=True):
    result = subprocess.run(args, cwd=cwd, capture_output=True, text=True)
    if ok and result.returncode:
        raise AssertionError(f'{args}:\n{result.stdout}\n{result.stderr}')
    return result


def git(cwd, *args):
    return run(cwd, 'git', *args).stdout.strip()


def commit(repo, message):
    git(repo, 'add', '.')
    git(repo, 'commit', '-m', message)


def identity(repo):
    git(repo, 'config', 'user.name', 'Workflow test')
    git(repo, 'config', 'user.email', 'workflow@example.invalid')


def sync(repo, action, ok=True):
    return run(repo, 'powershell', '-NoProfile', '-ExecutionPolicy', 'Bypass',
               '-File', str(repo / 'project/upstream.ps1'), '-Action', action, ok=ok)


def main():
    folder = ROOT / 'build/x86/_Build/tests' / uuid.uuid4().hex
    folder.mkdir(parents=True)
    source = folder / 'upstream'
    source.mkdir()
    git(source, 'init', '--initial-branch=master')
    identity(source)
    (source / 'project').mkdir()
    for name in ('common.ps1', 'upstream.ps1'):
        shutil.copy2(ROOT / 'project' / name, source / 'project' / name)
    (source / '.gitignore').write_text('build/\nprivate/\n')
    (source / 'shared.txt').write_text('base\n')
    commit(source, 'base')
    work = folder / 'work'
    git(folder, 'clone', str(source), str(work))
    git(work, 'remote', 'rename', 'origin', 'upstream')
    git(work, 'switch', '-c', 'development')
    identity(work)
    (work / 'local.txt').write_text('local feature\n')
    commit(work, 'local feature')
    local_head = git(work, 'rev-parse', 'HEAD')
    (source / 'incoming.txt').write_text('upstream fix\n')
    commit(source, 'upstream fix')
    sync(work, 'Check')
    report = (work / 'private/reviews/upstream-review.txt').read_text(encoding='utf-8-sig')
    assert 'upstream fix' in report and 'incoming.txt' in report
    sync(work, 'Integrate')
    assert (work / '.git/MERGE_HEAD').exists()
    assert git(work, 'rev-parse', 'HEAD') == local_head
    assert (work / 'incoming.txt').exists()
    assert git(work, 'branch', '--list', 'backup/*')
    sync(work, 'Abort')
    assert not (work / '.git/MERGE_HEAD').exists()
    assert not (work / 'incoming.txt').exists()
    assert git(work, 'rev-parse', 'HEAD') == local_head
    (work / 'shared.txt').write_text('local change\n')
    commit(work, 'conflicting local change')
    (source / 'shared.txt').write_text('remote change\n')
    commit(source, 'conflicting upstream fix')
    result = sync(work, 'Integrate', ok=False)
    assert result.returncode != 0
    assert (work / '.git/MERGE_HEAD').exists()
    assert '<<<<<<<' in (work / 'shared.txt').read_text()
    sync(work, 'Abort')
    assert (work / 'shared.txt').read_text() == 'local change\n'
    (work / 'dirty.txt').write_text('uncommitted\n')
    assert sync(work, 'Integrate', ok=False).returncode != 0
    assert not (work / '.git/MERGE_HEAD').exists()
    assert (work / 'dirty.txt').read_text() == 'uncommitted\n'
    print('PASS: upstream review, no-commit merge, backup, conflict stop, abort, dirty-tree protection')
    print(f'Fixture repositories: {folder}')


if __name__ == '__main__':
    main()
