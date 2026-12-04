#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""RTAL Erreger SD Card Builder V1.0.0 FINAL. Offline, no MIDI/firmware operations."""
import argparse
import base64
import hashlib
import json
import math
import os
from pathlib import Path
import re
import shutil
import stat
import struct
import tempfile
import zipfile
import zlib

VERSION = '1.0.0'
DOWNLOAD = 'https://j0kerpack.github.io/InfeKt-FM1/'
PREFIX = 'infekt-fm1_1.19.8/'
ROOT = 'RTAL_ERREGER'
NOTE = ('Local conversion and use only where permitted. Do not redistribute third-party assets without permission.\n'
        'Lokale Konvertierung und Nutzung nur im erlaubten Umfang. Keine Weitergabe fremder Assets ohne Erlaubnis.\n')


def require(ok, message):
    if not ok:
        raise ValueError(message)


def digest(data):
    return hashlib.sha256(data).hexdigest()


def read_member(z, name, maximum):
    matches = [i for i in z.infolist() if i.filename == name]
    require(len(matches) == 1, f'Missing or duplicate ZIP entry / Fehlt oder doppelt: {name}')
    info = matches[0]
    require(not info.is_dir() and info.file_size <= maximum and not info.flag_bits & 1,
            f'Invalid ZIP entry / Ungültiger Eintrag: {name}')
    with z.open(info) as f:
        data = f.read(maximum + 1)
    require(len(data) == info.file_size <= maximum, f'Invalid size: {name}')
    return data


def parse_bank(data, bank):
    # The published single-patch format is 267 bytes; patch payload is 256 7-bit bytes.
    frames = re.findall(rb'\xf0[^\xf0\xf7]*\xf7', data)
    require(b''.join(frames) == data, f'Invalid SysEx stream: {bank}')
    patches, extensions = {}, []
    expected_bank = {'A': 3, 'B': 4}[bank]
    last_slot = None
    for f in frames:
        require(all(v < 128 for v in f[1:-1]), f'Non-7-bit SysEx data: {bank}')
        if len(f) == 267 and f[:5] == b'\xf0\x00\x20\x33\x01' and f[6] == 0x10:
            require(f[7] == expected_bank, f'Unexpected bank number: {bank}')
            require(sum(f[5:265]) & 127 == f[265], f'Checksum error: {bank}/{f[8]}')
            slot = f[8]
            require(slot not in patches, f'Duplicate program: {bank}/{slot}')
            patches[slot] = f[9:265]
            last_slot = slot
        elif len(f) == 31 and f[:5] == b'\xf0\x7d\x49\x58\x01':
            require(f[5] == expected_bank and f[6] == last_slot and f[7] == 21
                    and (sum(f[4:-2]) & 127) == f[-2], f'Invalid extension: {bank}')
            require(f[6] not in extensions, 'Duplicate extension')
            extensions.append(f[6])
        else:
            raise ValueError(f'Unsupported SysEx frame: {bank}, {len(f)} bytes')
    require(set(patches) == set(range(128)), f'Incomplete factory bank: {bank}')
    return patches, extensions


def wav_samples(data):
    # Only the exact format used by the 1.19.8 installer is supported in V1.0.0 FINAL.
    require(len(data) >= 12 and data[:4] == b'RIFF' and data[8:12] == b'WAVE'
            and struct.unpack_from('<I', data, 4)[0] + 8 == len(data), 'Invalid RIFF/WAVE')
    pos, chunks = 12, {}
    while pos < len(data):
        require(pos + 8 <= len(data), 'Truncated WAV chunk')
        key, size = struct.unpack_from('<4sI', data, pos)
        start = pos + 8
        require(start + size + size % 2 <= len(data), 'Truncated WAV data')
        if key in (b'fmt ', b'data'):
            require(key not in chunks, 'Duplicate WAV chunk')
            chunks[key] = data[start:start+size]
        pos = start + size + size % 2
    fmt, audio = chunks.get(b'fmt ', b''), chunks.get(b'data', b'')
    require(len(fmt) >= 16 and struct.unpack_from('<HHIIHH', fmt) == (3, 1, 44100, 176400, 4, 32)
            and len(audio) == 2048*4, 'Unsupported wave source (expected mono float32, 2048 samples, 44100 Hz)')
    x = struct.unpack('<2048f', audio)
    require(all(math.isfinite(v) and abs(v) <= 16 for v in x), 'Invalid WAV sample')
    return x


def harmonic_record(data, name):
    x = wav_samples(data)
    n = len(x)
    mean = sum(x)/n
    x = [v-mean for v in x]
    tau = 2*math.pi
    cos = [math.cos(tau*k/n) for k in range(n)]
    sin = [math.sin(tau*k/n) for k in range(n)]
    amplitudes, phases = [], []
    for h in range(1,65):
        real = imag = 0.0
        for k,v in enumerate(x):
            j = (h*k)%n
            real += v*cos[j]
            imag -= v*sin[j]
        amplitudes.append(2*math.hypot(real,imag)/n)
        phases.append((math.atan2(imag,real)/tau + .25)%1)
    peak = max(abs(sum(a*math.sin(tau*(h*k/2048+p))
                       for h,(a,p) in enumerate(zip(amplitudes,phases),1))) for k in range(2048))
    require(peak > 1e-12, 'Silent or DC-only wave')
    require(isinstance(name,str) and 1 <= len(name) <= 10 and all(32 <= ord(c) <127 for c in name), 'Invalid wave name')
    record = name.encode('ascii').ljust(10,b' ') + b'\x00\x00'
    for a,p in zip(amplitudes,phases):
        record += struct.pack('<eH',a/peak,round(p*65536)%65536)
    require(len(record)==268, 'Internal record length error')
    # Erreger stores the 268-byte harmonic record followed by a little-endian CRC32.
    return record + struct.pack('<I', zlib.crc32(record) & 0xffffffff)


def read_factory(path, log):
    files = {}; extensions = []
    with zipfile.ZipFile(path) as z:
        for bank in 'AB':
            src = PREFIX + f'banks/factory_InfeKt_{bank}_001-128.syx'
            data = read_member(z,src,65536)
            patches, ext = parse_bank(data,bank)
            for i,b in patches.items(): files[f'{ROOT}/{bank}/P{i:03}.rtd']=b
            extensions += [f'{bank}/P{i:03}' for i in ext]
            log(f'Factory {bank}: 128/128 OK')
        html = read_member(z,PREFIX+'infekt-fm1.html',8*1024*1024).decode('utf-8')
        matches = re.findall(r'<script\b[^>]*\bid=[\"\']wavedata[\"\'][^>]*>(.*?)</script\s*>',html,re.S|re.I)
        require(len(matches)==1,'Missing or ambiguous wavedata JSON')
        waves = json.loads(matches[0])['waves']
        require(isinstance(waves,list) and len(waves)==9,'Expected exactly nine wave sources')
        slots=set()
        for w in waves:
            slot=w['slot']; require(type(slot) is int and 2<=slot<=10 and slot not in slots,'Invalid or duplicate wave slot')
            slots.add(slot)
            require(isinstance(w['wav'],str) and len(w['wav'])<=65536,'Invalid embedded wave length')
            rec=harmonic_record(base64.b64decode(w['wav'],validate=True),w['name'])
            files[f'{ROOT}/WAVES/W{slot:02}.bin']=rec
            log(f'W{slot:02}: {w["name"]} OK')
        credits=read_member(z,PREFIX+'CREDITS.txt',65536)
    return files, credits, extensions


def read_user(path,log):
    files={}; notes={}
    with zipfile.ZipFile(path) as z:
        for i in range(128):
            key=f'{ROOT}/U/P{i:03}.rtd'; b=read_member(z,key,275)
            require(len(b)==275 and b[:4]==b'ERR2' and (zlib.crc32(b[:271])&0xffffffff)==int.from_bytes(b[271:],'little'),f'Invalid ERR2/CRC32: {key}')
            require(all(v<=127 for v in b[4:271]) and b[260]<=1 and b[264]<=4 and b[269]<=1,f'Invalid parameter: {key}')
            files[key]=b
        for key in ('ASSET_RIGHTS.txt','README.txt','USER_128_INDEX.csv'):
            if key in z.namelist(): notes['USER_'+key]=read_member(z,key,256*1024)
    log('RTAL USER: 128/128 CRC32 OK')
    return files,notes


def prepare(installer,user,log=print):
    files,credits,ext=read_factory(installer,log)
    u,notes=read_user(user,log); files.update(u)
    require(len(files)==393,'Unexpected output count')
    report={'builder':VERSION,'firmware':'Erreger V1.0.0 FINAL','upstream':'InfeKt-FM1 1.19.8','factory':256,'user':128,'waves':9,
            'ignored_extensions':ext,'extension_policy':'Raw 256-byte factory compatibility; extension data not imported (matches legacy RTAL library).',
            'sha256':{k:digest(v) for k,v in sorted(files.items())}}
    notes.update({'ORIGINAL_CREDITS.txt':credits,'LOCAL_USE.txt':NOTE.encode(), 'BUILD_REPORT.json':json.dumps(report,indent=2).encode()})
    log(f'Compatibility / Kompatibilität: {len(ext)} extension frame(s) not imported: '+', '.join(ext))
    return files,notes


def make_output(parent,files,notes):
    parent=Path(parent).resolve(strict=True)
    require(parent.is_dir(),'Output must be an existing directory')
    # Never overwrite an existing build. A new named directory is created each time.
    out=Path(tempfile.mkdtemp(prefix='ERREGER_SD_',dir=parent))
    try:
        for k,b in {**files,**notes}.items():
            dest=out/k; dest.parent.mkdir(parents=True,exist_ok=True); dest.write_bytes(b)
        archive=out/'RTAL_ERREGER_LOCAL.zip'
        with zipfile.ZipFile(archive,'x',zipfile.ZIP_DEFLATED) as z:
            for k,b in {**files,**notes}.items(): z.writestr(k,b)
        with zipfile.ZipFile(archive) as z:
            require(z.testzip() is None and all(z.read(k)==b for k,b in files.items()),'Output ZIP verification failed')
        return out
    except BaseException:
        shutil.rmtree(out,ignore_errors=True)
        raise


def no_link(path):
    if path.exists() or path.is_symlink():
        s=path.lstat()
        require(not stat.S_ISLNK(s.st_mode) and not (getattr(s,'st_file_attributes',0)&0x400),f'Link/reparse point not supported: {path}')


def atomic_write(path,data):
    fd,tmp=tempfile.mkstemp(prefix='.rtal_',dir=path.parent)
    try:
        with os.fdopen(fd,'wb') as f: f.write(data); f.flush(); os.fsync(f.fileno())
        os.replace(tmp,path)
    finally:
        if os.path.exists(tmp): os.unlink(tmp)


def validate_install_paths(card, backup_parent):
    card=Path(card).resolve(strict=True); backup_parent=Path(backup_parent).resolve(strict=True)
    require(card.is_dir() and backup_parent.is_dir(),'Select existing folders')
    require(card.name.casefold()!=ROOT.casefold(),'Select SD root, not RTAL_ERREGER itself')
    require(not backup_parent.is_relative_to(card),'PC output/backup folder must be outside SD destination')
    return card, backup_parent

def install_sd(card,files,backup_parent,replace=False,log=print):
    card,backup_parent=validate_install_paths(card,backup_parent)
    root=card/ROOT; no_link(root)
    require(not root.exists() or root.is_dir(),'Invalid existing RTAL_ERREGER path')
    require(not backup_parent.is_relative_to(root),'Backup must be outside RTAL_ERREGER')
    if root.exists():
        for p in root.rglob('*'):
            no_link(p); require(p.is_file() or p.is_dir(),f'Unsupported filesystem object: {p}')
    changes=[]
    for key,b in sorted(files.items()):
        target=card/key
        no_link(target.parent); no_link(target)
        require(not target.parent.exists() or target.parent.is_dir(),f'Invalid parent: {target.parent}')
        require(not target.exists() or target.is_file(),f'Invalid target: {target}')
        if target.exists() and target.read_bytes()==b: continue
        changes.append((target,b,target.exists()))
    conflicts=sum(exists for _,_,exists in changes)
    require(replace or conflicts==0,f'{conflicts} differing existing file(s). No writes; explicit replace permission required.')
    if not changes:
        log('SD: already identical / bereits identisch'); return None
    backup=None
    if root.exists():
        backup=Path(tempfile.mkdtemp(prefix='ERREGER_BACKUP_',dir=backup_parent))
        shutil.copytree(root,backup/ROOT)
        for p in root.rglob('*'):
            if p.is_file(): require((backup/ROOT/p.relative_to(root)).read_bytes()==p.read_bytes(),f'Backup verification failed: {p}')
        log(f'Backup verified / Sicherung geprüft: {backup}')
    done=[]
    try:
        for target,b,existed in changes:
            target.parent.mkdir(parents=True,exist_ok=True)
            atomic_write(target,b); done.append((target,existed))
        require(all((card/k).read_bytes()==b for k,b in files.items()),'SD verification failed')
    except BaseException as e:
        errors=[]
        for target,existed in reversed(done):
            try:
                if existed: atomic_write(target,(backup/target.relative_to(card)).read_bytes())
                else: target.unlink()
            except Exception as undo: errors.append(str(undo))
        raise RuntimeError(f'SD write failed: {e}; rollback errors: {errors}; backup: {backup}. Check card before use.') from e
    log(f'SD verified / geprüft: {len(files)} files; {len(changes)} written; {conflicts} replaced')
    return backup


def main():
    p=argparse.ArgumentParser(description='RealTimeAudioLab Erreger SD CARD BUILDER V'+VERSION)
    p.add_argument('--installer',type=Path); p.add_argument('--user',type=Path); p.add_argument('--output',type=Path)
    p.add_argument('--sd-root',type=Path,help='Optional mounted SD root, not RTAL_ERREGER itself')
    p.add_argument('--replace-existing',action='store_true',help='Explicitly allow replacement of differing files after verified backup')
    p.add_argument('--accept-local-use',action='store_true',help='Confirm authorized local use and no unauthorized redistribution')
    args=p.parse_args()
    if not any((args.installer,args.user,args.output,args.sd_root,args.accept_local_use,args.replace_existing)):
        from builder_gui import run
        run(); return
    if not (args.installer and args.user and args.output and args.accept_local_use): p.error('--installer, --user, --output and --accept-local-use required')
    try:
        if args.sd_root: validate_install_paths(args.sd_root,args.output)
        files,notes=prepare(args.installer,args.user)
        out=make_output(args.output,files,notes); print('BUILD OK:',out)
        if args.sd_root: install_sd(args.sd_root,files,args.output,args.replace_existing)
    except Exception as e:
        p.exit(1,f'ERROR / FEHLER: {e}\n')

if __name__=='__main__': main()
