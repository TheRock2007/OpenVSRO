"""Check product separation, legacy migration, private config and architecture guards."""
from pathlib import Path
import struct
import sys
import uuid

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT/'project'))
import layout


def pe(path, architecture=0x8664, suffix=b''):
    data = bytearray(128)
    data[:2] = b'MZ'
    struct.pack_into('<I', data, 0x3C, 0x40)
    data[0x40:0x44] = b'PE\0\0'
    struct.pack_into('<H', data, 0x44, architecture)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(data + suffix)


def main():
    fixture = ROOT/'build/x86/_Build/tests'/('layout-'+uuid.uuid4().hex)
    fixture.mkdir(parents=True)
    layout.ROOT = fixture
    old = fixture/'build/x64/bin'
    for file in ('GatewayServer.exe','smc.exe','CommonGuiControl.dll','SMPlugins/Notice.dll',
                 'sro_client.exe','CertificationServer.exe','GFXFileManager.dll'):
        pe(old/file)
    pe(old/'WrongArchitecture.dll', 0x14C)
    edited = fixture/'build/x64/Client/sro_client.exe'
    pe(edited, suffix=b'keep existing output')
    preserved = edited.read_bytes()
    arch, cache = layout.prepare_layout('x64')
    assert sorted(p.name for p in arch.iterdir()) == ['Certificate','Client','SMC','ServerFiles','_Build']
    assert (arch/'ServerFiles/GatewayServer.exe').exists()
    assert (arch/'SMC/smc.exe').exists() and (arch/'SMC/SMPlugins/Notice.dll').exists()
    assert (arch/'Certificate/CertificationServer.exe').exists()
    assert edited.read_bytes() == preserved
    assert not (arch/'ServerFiles/WrongArchitecture.dll').exists()
    assert (cache/'legacy/bin/WrongArchitecture.dll').exists()
    assert len(layout.stage_shared_library(arch)) == 2
    pe(arch/'ServerFiles/GFXFileManager.dll', 0x14C)
    try: layout.stage_shared_library(arch)
    except RuntimeError: pass
    else: raise AssertionError('Mixed-architecture DLL was accepted')
    private = fixture/'runtime/x64'
    for file in ('Server.cfg','SMC/ServiceManager.cfg','Config/Certification.xml'):
        target = private/file
        target.parent.mkdir(parents=True,exist_ok=True)
        target.write_text('TEST_ONLY')
    layout.stage_configuration(arch, private)
    assert (arch/'ServerFiles/Server.cfg').read_text() == 'TEST_ONLY'
    assert (arch/'SMC/ServiceManager.cfg').read_text() == 'TEST_ONLY'
    assert (arch/'Certificate/Config/Certification.xml').read_text() == 'TEST_ONLY'
    print('PASS: separated products, safe migration, private configuration and DLL architecture guards')


if __name__ == '__main__': main()
