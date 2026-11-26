"""Exercise .xy/.oxy save and cold reopen through the production SDK companion."""
import argparse
import base64
import json
import shutil
import struct
import subprocess
import sys
import zlib
from pathlib import Path
from tempfile import TemporaryDirectory

p=argparse.ArgumentParser(description=__doc__)
p.add_argument('sdk',type=Path)
p.add_argument('xy_format',type=Path)
a=p.parse_args()
sdk=a.sdk.resolve()
sys.path[:0]=[str(sdk),str(a.xy_format.resolve())]
from tooling.bar_controls_profile import companion_unit
from xy.rle import decode_project, encode_project
from xy.serialization import parse_image

here=Path(__file__).resolve().parent
platform=sdk/'sdk/platform/opxy-1.2.1'
seed=here.parent/'fixtures/NED1.xy'
out=decode_project(seed.read_bytes())[1]
span=next(s for s in parse_image(out).spans if (s.track,s.pattern,s.name)==(4,1,'notes'))
with TemporaryDirectory() as name:
    d=Path(name)
    generated=companion_unit(platform,d)
    shutil.copyfile(platform/'bar_dense_probe.cpp',d/'probe.cpp')
    shutil.copyfile(here/'edit_companion.cpp',d/'test.cpp')
    shutil.copyfile(here/'gui_case.inc',d/'gui_case.inc')
    shutil.copyfile(platform/'bar_controls_display.cpp',d/'display.cpp')
    shutil.copyfile(here/'multi_case.inc',d/'multi_case.inc')
    stock=(platform/'stock.hpp').read_text().replace('typedef __UINTPTR_TYPE__ Address;',
                  'typedef __UINTPTR_TYPE__ Address;\nAddress host_stock_address(Address);')
    stock=stock.replace('reinterpret_cast<T*>(address)','reinterpret_cast<T*>(host_stock_address(address))')
    stock=stock.replace('inline u32 word(u32 address) {','inline Address word(u32 address) { if(address==0x840a0524) return *reinterpret_cast<Address*>(host_stock_address(address));')
    stock=stock.replace('const volatile u32*>(address)','const volatile u32*>(host_stock_address(address))')
    stock=stock.replace('word(kTicks96),','static_cast<u32>(word(kTicks96)),')
    (d/'stock.hpp').write_text(stock)
    exe=d/'check'
    subprocess.run(['c++','-std=c++11','-O2','-Wall','-Werror','-I'+str(d),
                    '-I'+str(platform),'-I'+str(sdk/'sdk/include'),'-I'+str(sdk/'tests/fixtures'),
                    str(d/'test.cpp'),str(d/'probe.cpp'),str(d/'display.cpp'),str(generated),'-o',str(exe)],check=True)
    rows=d/'seed.bin'
    rows.write_bytes(out[span.start:span.end])
    target=d/'TAKE.xy'
    def run(mode):
        subprocess.run([exe,mode,rows,seed,target],check=True)
    run('write')
    oxy=target.with_suffix('.oxy')
    raw=oxy.read_bytes()
    doc=json.loads(raw)
    assert doc['project']=={'bytes':target.stat().st_size,'crc32':f'{zlib.crc32(target.read_bytes()):08x}'}
    assert bytes.fromhex(doc['sections']['open-xy.bar-notes']['row'])[8]==92
    run('read')
    target.write_bytes(target.read_bytes()+b'!')
    run('ignore')
    target.write_bytes(seed.read_bytes())
    for change in ({'version':2},{'row':'00'},{'row':'zz'*12},{'row':'ff'*12}):
        doc=json.loads(raw)
        doc['sections']['open-xy.bar-notes'].update(change)
        oxy.write_text(json.dumps(doc))
        run('ignore')
    oxy.unlink()
    run('ignore')
    run('fail')
    print('PASS real companion write, independent-process reopen, visible edited row, stale/malformed/missing data and failed write')

    # The real delivery pair supplies 239 notes. The host double verifies the
    # native save's 120 rows individually; the actual SDK writes the companion.
    dense=here.parent/'fixtures/SOLO239.xy'
    raw_image=decode_project(dense.read_bytes())[1]
    actual=parse_image(raw_image)
    assert all(p.note_count==(120 if p.track==4 else 0) for p in actual.patterns)
    ns=next(s for s in actual.spans if (s.track,s.pattern,s.name)==(4,1,'notes'))
    lower=raw_image[ns.start:ns.end]
    original=json.loads(dense.with_suffix('.oxy').read_bytes())
    upper=base64.b64decode(original['sections']['open-xy.bar-notes']['notes'],validate=True)
    assert len(lower)==120*12 and len(upper)==119*12
    rows.write_bytes(lower)
    oracle=d/'oracle.bin'
    oracle.write_bytes(lower+upper)
    for mode in ('cap-write','cap-read'):
        subprocess.run([exe,mode,rows,dense,target,oracle],check=True)
    saved_doc=json.loads(oxy.read_bytes())
    assert target.read_bytes()==dense.read_bytes()
    saved=base64.b64decode(saved_doc['sections']['open-xy.bar-notes']['notes'],validate=True)
    assert len(saved)==120*12 and saved[:-12]==upper
    for encoded in (base64.b64encode(saved+b'X'*12).decode(),base64.b64encode(saved[:-1]).decode(),'@'):
        corrupt=json.loads(oxy.read_bytes())
        corrupt['sections']['open-xy.bar-notes']['notes']=encoded
        oxy.write_text(json.dumps(corrupt))
        subprocess.run([exe,'ignore',rows,dense,target],check=True)
    print('PASS 239 original events intact, 240th edited and cold-reopened, full stock list, all eight pages, overflow bounds')

    octet=here.parent/'fixtures/OCTET.xy'
    head,image=decode_project(octet.read_bytes())
    layout=parse_image(image)
    sections=json.loads(octet.with_suffix('.oxy').read_bytes())['sections']
    record=struct.Struct('<iIBBBB')
    def key(t):
        return 'open-xy.bar-notes'+('' if t==4 else '-'+str(t))
    def note_span(t):
        return next(s for s in layout.spans if (s.track,s.pattern,s.name)==(t,1,'notes'))
    def upper(sections,t):
        return list(record.iter_unpack(base64.b64decode(sections[key(t)]['notes'],validate=True)))
    def packed(notes):
        return b''.join(record.pack(*n) for n in notes)
    banks=[]
    complete=[]
    original=[]
    restored=[]
    edited=bytearray(image)
    for t in range(1,9):
        span=note_span(t)
        lo=list(record.iter_unpack(image[span.start:span.end]))
        all_rows=lo+upper(sections,t)
        assert all_rows==sorted(all_rows) and len(all_rows)==(239 if t in (4,5) else 240)
        original.append(list(all_rows))
        if t in (4,5):
            assert all(row[0]//480 not in (113,127) for row in all_rows)
            all_rows.append((127*480,380+31*(t-1),85+t-1,92+t-1,0,0))
        complete.append(all_rows)
        resident=all_rows[-120:] if t==4 else all_rows[:120]
        banks.append(packed(lo))
        restored.append(packed(resident))
        edited[span.start:span.end]=restored[-1]
    oracle=d/'octet.bin'
    oracle.write_bytes(b''.join(banks+restored+[packed(n) for n in original]))
    oracle.with_suffix('.bin.xy').write_bytes(encode_project(head,bytes(edited)))
    for mode in ('octet-write','octet-read'):
        subprocess.run([exe,mode,rows,octet,target,oracle],check=True)
    idle_doc=json.loads(Path(str(target)+'.idle.oxy').read_bytes())
    assert not any(k.startswith('open-xy.bar-notes') for k in idle_doc['sections'])
    saved_doc=json.loads(oxy.read_bytes())
    assert saved_doc['project']=={'crc32':f'{zlib.crc32(target.read_bytes()):08x}','bytes':target.stat().st_size}
    _,saved_image=decode_project(target.read_bytes())
    for t in range(1,9):
        span=note_span(t)
        actual=list(record.iter_unpack(saved_image[span.start:span.end]))+upper(saved_doc['sections'],t)
        assert sorted(actual)==complete[t-1]
    print('PASS eight independently editable playback views, each at 240, 241 refused per track; all 1920 notes matched after cold reopen')
    print('PASS roll note payloads and all eight page masks on all eight tracks before page selection, after edits and on cold reopen')
