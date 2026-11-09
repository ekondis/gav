#!/usr/bin/env python3
"""Check the original 063f menu turn-taking and 0e7a motion instruction traces."""
import importlib.util
import pathlib
import subprocess
import tempfile
ROOT=pathlib.Path(__file__).resolve().parents[2]
spec=importlib.util.spec_from_file_location('oracle',ROOT/'analysis/original-oracle.py')
module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module)
exe=(ROOT/'original-binaries/AV.EXE').read_bytes()

def initial():
    oracle=module.Oracle()
    # 09af initializes right phase 0/jump 1, left phase -1/jump 0, active right.
    for side in range(2):
        for offset,value in [(0x98c,64+162*side),(0x9e4,173),(0x9e8,side-1),(0x9be,0)]:oracle.word(offset+side*2,value)
        for offset,value in [(0,0),(2,0),(4,side)]:oracle.word(0x9c8+side*6+offset,value)
    oracle.word(0x9d6,1);oracle.word(0x9e2,0)
    # Execute the actual turn-taking instructions, not a Python replacement.
    for line in (ROOT/'analysis/instructions.tsv').read_text().splitlines():
        address,raw,text=line.split('\t',2);address=int(address,16)
        if 0x64b<=address<0x686:
            raw=bytes.fromhex(raw)
            assert raw==exe[512+address:512+address+len(raw)]
            oracle.code[address]=(len(raw),text)
    # Explicit harness stop immediately before the rendering sequence.
    oracle.code[0x686]=(0,'RET')
    return oracle

expected=[];o=initial();starts=[];previous=[-1,-1]
for tick in range(1200):
    if tick==600:o=initial();previous=[-1,-1]
    o.run(0x64b)
    phases=[o.word(0x9e8+side*2) for side in range(2)]
    for side in range(2):
        if phases[side]==1 and previous[side]<1:starts.append(side)
    previous=phases
    expected.append([o.word(0x9d6),o.word(0x9e2)]+[o.word(offset+side*2) for side in range(2) for offset in [0x98c,0x9e4,0x9e8,0x9be]])
assert starts[:8]==[1,0,1,0,1,0,1,0],starts[:8]
with tempfile.TemporaryDirectory(prefix='av-menu-') as tmp:
    binary=pathlib.Path(tmp)/'menu'
    subprocess.run(['g++','-std=c++11','-Wall','-Wextra','-fsanitize=undefined','-fno-sanitize-recover=all','-I'+str(ROOT/'gav'),str(ROOT/'gav/tests/original_menu_probe.cpp'),'-o',str(binary)],check=True)
    run=subprocess.run([str(binary)],check=True,text=True,capture_output=True)
    actual=[list(map(int,line.split())) for line in run.stdout.splitlines()]
    assert len(actual)==len(expected)
    for tick,(a,e) in enumerate(zip(actual,expected)):
        # GAV omits DOS's phase-19 -4 adjustment: its menu jump sprite has
        # no corresponding four-row downward shift. Descent is thus y + 4.
        for side in range(2):
            base=2+side*4
            if e[base+3]==3: e[base+1]+=4
        assert a==e,f'tick {tick}: actual {a}, adapted original {e}'
print('1200 menu ticks passed against original traces with the documented sprite-offset adjustment')
