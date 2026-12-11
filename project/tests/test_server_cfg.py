"""Check configuration updates across brace layouts without real credentials."""
from pathlib import Path
import sys
ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'tools'))
from server_cfg import set_block_value


def main():
    path=ROOT/'build/x86/_Build/tests/server-cfg-test.cfg'
    path.parent.mkdir(parents=True,exist_ok=True)
    for header in ['GatewayServer {\r\n','GatewayServer\r\n{\r\n']:
        original='// untouched\r\n'+header+'\tURL "http://host/{not-a-block}"\r\n}\r\nOther { Value 1 }\r\n'
        path.write_bytes(original.encode())
        assert set_block_value(str(path),'GatewayServer','CertifyUserKey','TEST_ONLY')=='added'
        assert set_block_value(str(path),'GatewayServer','CertifyUserKey','CHANGED')=='replaced'
        actual=path.read_bytes()
        assert actual.count(b'CertifyUserKey')==1
        assert b'URL "http://host/{not-a-block}"' in actual
        assert b'Other { Value 1 }' in actual
    print('PASS: brace layouts, quoted URLs/braces, replacement and unrelated blocks')


if __name__=='__main__': main()
