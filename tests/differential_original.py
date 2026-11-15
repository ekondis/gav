#!/usr/bin/env python3
"""Differential fixtures against instruction-level execution of original routines."""
import importlib.util
import pathlib
import random
import subprocess
import tempfile
ROOT=pathlib.Path(__file__).resolve().parents[2]
spec=importlib.util.spec_from_file_location('oracle',ROOT/'analysis/original-oracle.py')
module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module)
rng=random.Random(0x4156)
cases=[];expected=[]
# Preserve exact field order used by original_probe.cpp.
for mode in range(3):
    for case in range(1500):
        o=module.Oracle()
        row=[mode]
        for side in range(2):
            x=rng.randint(3+side*155,122+side*155)
            y=rng.randint(118,173)
            phase=rng.choice([-2,-1]+list(range(38)))
            contact=rng.randrange(2)
            left,right,jump=[rng.randrange(2) for _ in range(3)]
            row.extend([x,y,phase,contact,left,right,jump])
            o.word(0x990+side*2,64+side*162)
            for address,value in [(0x98c,x),(0x9e4,y),(0x9e8,phase),(0x9de,contact)]:o.word(address+side*2,value)
            for offset,value in [(0,-2*left),(2,2*right),(4,jump)]:o.word(0x9c8+side*6+offset,value)
        # Include natural nearby contacts and exact net rows as well as generic positions.
        if case%3==0:
            side=case%2;bx=o.word(0x98c+side*2)+side*7+rng.randint(-23,23);by=o.word(0x9e4+side*2)+rng.randint(-23,23)
        elif case%3==1: bx=rng.randint(125,162);by=rng.randint(80,100)
        else: bx=rng.randint(5,283);by=rng.randint(13,178)
        oldx=bx+rng.randint(-6,6);oldy=by+rng.randint(-6,6)
        fx=bx*64+rng.randrange(64);fy=by*64+rng.randrange(64)
        vx=rng.choice([-1000,-320,-319,-33,-32,-17,-1,0,1,17,32,33,319,320,1000])
        vy=rng.choice([-1000,-320,-319,-33,-32,-17,-1,0,1,17,32,33,319,320,1000])
        last=rng.randrange(3);touch=rng.randrange(4);boost=rng.randrange(2);random_state=rng.randrange(65536);waiting=rng.randrange(2)
        row.extend([bx,by,oldx,oldy,fx,fy,vx,vy,last,touch,boost,random_state,waiting])
        for address,value in zip([0x9c6,0x98a,0xa3a,0x9c4,0xa40,0x9ec,0x988,0x9b6,0x9d6,0x9dc,0x9bc,0x9e2,0xa4b],row[-13:]):o.word(address,value)
        result=o.run([0xe7a,0x1006,0x1121][mode])
        out=[]
        for side in range(2):out.extend(o.word(a+side*2) for a in [0x98c,0x9e4,0x9e8,0x9de,0x9be,0x990])
        out.extend(o.word(a) for a in [0x9c6,0x98a,0xa3a,0x9c4,0xa40,0x9ec,0x988,0x9b6,0x9d6,0x9dc,0x9bc,0xa4b])
        out.append(result if mode==1 else 1)
        cases.append(row);expected.append(out)
with tempfile.TemporaryDirectory(prefix='av-differential-') as tmp:
    binary=pathlib.Path(tmp)/'probe'
    subprocess.run(['g++','-std=c++11','-Wall','-Wextra','-I'+str(ROOT/'gav'),str(ROOT/'gav/tests/original_probe.cpp'),str(ROOT/'gav/OriginalMatch.cpp'),'-o',str(binary)],check=True)
    run=subprocess.run([str(binary)],input=''.join(' '.join(map(str,row))+'\n' for row in cases),text=True,capture_output=True,check=True)
    actual=[list(map(int,line.split())) for line in run.stdout.splitlines()]
    assert len(actual)==len(expected)
    for i,(want,got) in enumerate(zip(expected,actual)):
        if want!=got:
            print('First mismatch case',i,'input',cases[i]);print('original',want);print('core    ',got)
            raise SystemExit(1)
print(f'{len(cases)} exact instruction-level differential cases passed (1500 each: players, flight, contact/net)')
