"""Exercise generated-path cleanup, read-only files, tracked source and active-build protection."""
import importlib.util
from pathlib import Path
import stat
import subprocess
import sys
import uuid

ROOT=Path(__file__).resolve().parents[2]
spec=importlib.util.spec_from_file_location('cleanup',ROOT/'project/clean.py')
cleanup=importlib.util.module_from_spec(spec)
spec.loader.exec_module(cleanup)


def main():
    fixture=ROOT/'build/x86/_Build/tests'/('cleanup-'+uuid.uuid4().hex)
    fixture.mkdir(parents=True)
    subprocess.run(['git','init','-q',str(fixture)],check=True)
    (fixture/'source.cpp').write_text('source must remain\n')
    subprocess.run(['git','-C',str(fixture),'add','source.cpp'],check=True)
    private=fixture/'runtime/x64/Server.cfg'
    private.parent.mkdir(parents=True)
    private.write_text('TEST_ONLY')
    generated=fixture/'build/x64/obj/readonly.obj'
    generated.parent.mkdir(parents=True)
    generated.write_text('generated')
    generated.chmod(stat.S_IREAD)
    cleanup.ROOT=fixture
    cleanup.remove_generated('build')
    assert not (fixture/'build').exists() and private.read_text()=='TEST_ONLY'
    try: cleanup.remove_generated('source.cpp')
    except RuntimeError: pass
    else: raise AssertionError('Tracked source was not protected')
    lock=fixture/'build/x64/_Build/.build.lock'
    lock.parent.mkdir(parents=True)
    helper_code='''import ctypes,sys
from ctypes import wintypes
k=ctypes.WinDLL('kernel32',use_last_error=True)
k.CreateFileW.restype=wintypes.HANDLE
h=k.CreateFileW(sys.argv[1],0xC0000000,0,None,4,0x80,None)
if h==wintypes.HANDLE(-1).value: raise RuntimeError(ctypes.get_last_error())
print('locked',flush=True)
sys.stdin.read(1)
k.CloseHandle.argtypes=[wintypes.HANDLE]
k.CloseHandle(h)
'''
    child=subprocess.Popen([sys.executable,'-c',helper_code,str(lock)],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True)
    try:
        assert child.stdout.readline().strip()=='locked'
        try: cleanup.assert_no_active_builds()
        except RuntimeError: pass
        else: raise AssertionError('Active build lock was not protected')
    finally:
        child.communicate('x',timeout=5)
    cleanup.assert_no_active_builds()
    assert (fixture/'source.cpp').read_text()=='source must remain\n'
    print('PASS: cleanup removed generated/read-only data and preserved tracked source, private config and active build locks')


if __name__=='__main__': main()
