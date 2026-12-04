#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Local integration tests. Requires user-supplied installer and USER ZIP, optional private reference ZIP. No fixture assets shipped."""
import argparse
import io
from pathlib import Path
import tempfile
import zipfile
import zlib
from unittest.mock import patch
import sd_builder as s


def reject(fn, title):
    try: fn()
    except (ValueError, KeyError, zipfile.BadZipFile, RuntimeError) as e:
        print('PASS reject:', title, '-', str(e).splitlines()[0][:130]); return
    raise AssertionError('Expected rejection: '+title)


def rewrite_zip(source, target, key, edit):
    with zipfile.ZipFile(source) as a, zipfile.ZipFile(target,'w',zipfile.ZIP_DEFLATED) as b:
        for name in a.namelist():
            if name.endswith('/'):continue
            v=a.read(name)
            if name==key:v=edit(v)
            if v is not None:b.writestr(name,v)


def main():
    p=argparse.ArgumentParser(); p.add_argument('--installer',required=True,type=Path); p.add_argument('--user',required=True,type=Path); p.add_argument('--reference',type=Path); a=p.parse_args()
    with tempfile.TemporaryDirectory() as d:
        base=Path(d); pc=base/'pc'; pc.mkdir(); card=base/'card'; card.mkdir()
        files,notes=s.prepare(a.installer,a.user)
        assert len(files)==393 and sum(k.endswith('.rtd') for k in files)==384
        assert all(len(v)==272 and int.from_bytes(v[-4:],'little')==zlib.crc32(v[:-4]) for k,v in files.items() if k.endswith('.bin'))
        print('PASS output 384 presets + 9 valid CRC32 waves')
        if a.reference:
            with zipfile.ZipFile(a.reference) as z:
                for bank,n in [('A',128),('B',128),('U',128),('WAVES',9)]:
                    selected={k:b for k,b in files.items() if k.startswith(f'RTAL_ERREGER/{bank}/')}
                    assert len(selected)==n and all(z.read(k)==b for k,b in selected.items())
                    print(f'PASS reference {bank}: {n}/{n} byte-identical')
        out=s.make_output(pc,files,notes)
        assert all((out/k).read_bytes()==v for k,v in files.items())
        with zipfile.ZipFile(out/'RTAL_ERREGER_LOCAL.zip') as z:
            assert z.testzip() is None and all(z.read(k)==v for k,v in files.items())
        print('PASS output directory + local ZIP + credits + report')
        s.install_sd(card,files,pc)
        assert all((card/k).read_bytes()==v for k,v in files.items())
        print('PASS fresh SD installation')
        assert s.install_sd(card,files,pc) is None
        print('PASS identical SD installation is a no-op')
        root=card/s.ROOT; personal=root/'U/P000.rtd'; personal.write_bytes(b'personal-test-content')
        (root/'MIDI.bin').write_bytes(b'personal-midi-settings'); (card/'OTHER.TXT').write_bytes(b'other')
        reject(lambda:s.install_sd(card,files,pc),'conflict without replace flag')
        assert personal.read_bytes()==b'personal-test-content'
        backup=s.install_sd(card,files,pc,True)
        assert (backup/s.ROOT/'U/P000.rtd').read_bytes()==b'personal-test-content'
        assert (backup/s.ROOT/'MIDI.bin').read_bytes()==b'personal-midi-settings'
        assert (root/'MIDI.bin').read_bytes()==b'personal-midi-settings' and (card/'OTHER.TXT').read_bytes()==b'other'
        assert personal.read_bytes()==files[f'{s.ROOT}/U/P000.rtd']
        print('PASS replacement with verified full backup; MIDI.bin and unrelated file preserved')
        # Inject a failure after the first write; first modified file must be restored.
        first=card/f'{s.ROOT}/A/P000.rtd'; second=card/f'{s.ROOT}/A/P001.rtd'
        first.write_bytes(b'first-original'); second.write_bytes(b'second-original')
        real=s.atomic_write; calls=[0]
        def fail_second(p,data):
            calls[0]+=1
            if calls[0]==2:raise OSError('injected write failure')
            return real(p,data)
        with patch.object(s,'atomic_write',fail_second):reject(lambda:s.install_sd(card,files,pc,True),'injected write failure')
        assert first.read_bytes()==b'first-original' and second.read_bytes()==b'second-original'
        print('PASS rollback after simulated write failure')
        bad=base/'bad.zip'; bank=s.PREFIX+'banks/factory_InfeKt_A_001-128.syx'
        def corrupt(b):return b[:10]+bytes([b[10]^1])+b[11:]
        rewrite_zip(a.installer,bad,bank,corrupt)
        reject(lambda:s.read_factory(bad,lambda _:None),'factory checksum corruption')
        rewrite_zip(a.installer,bad,bank,lambda b:None)
        reject(lambda:s.read_factory(bad,lambda _:None),'missing bank')
        rewrite_zip(a.user,bad,f'{s.ROOT}/U/P000.rtd',corrupt)
        reject(lambda:s.read_user(bad,lambda _:None),'USER CRC corruption')
        rewrite_zip(a.user,bad,f'{s.ROOT}/U/P127.rtd',lambda b:None)
        reject(lambda:s.read_user(bad,lambda _:None),'missing USER slot')
        # No extraction of arbitrary ZIP member paths: unknown entries are never used.
        with zipfile.ZipFile(bad,'a') as z:z.writestr('../../should_not_be_written.txt','not a recognized asset')
        reject(lambda:s.read_user(bad,lambda _:None),'incomplete USER with unrelated traversal entry')
        assert not (base/'should_not_be_written.txt').exists()
        # Validate known wave parser rejects malformed WAV header.
        reject(lambda:s.harmonic_record(b'not wave','test'),'invalid WAV')
        print('ALL INTEGRATION TESTS PASSED')

if __name__=='__main__':main()
