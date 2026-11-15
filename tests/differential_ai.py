#!/usr/bin/env python3
import importlib.util,pathlib,random,subprocess,tempfile
ROOT=pathlib.Path(__file__).resolve().parents[2]
spec=importlib.util.spec_from_file_location('oracle',ROOT/'analysis/original-oracle.py');module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module)
rng=random.Random(0x4149);cases=[];expected=[]
for side in range(2):
 for case in range(2000):
  row=[side,rng.randint(3,122),rng.randint(158,277),rng.randint(5,283),rng.randint(13,178),rng.randint(-1000,1000),rng.randint(-319,319),rng.randint(13,200),rng.randrange(65536),rng.randrange(2),rng.randrange(4),rng.randrange(6),rng.randrange(20),rng.randrange(3),rng.randrange(4)]
  o=module.Oracle()
  for address,value in zip([0x98c,0x98e,0x9c6,0x98a,0x988,0x9b6,0xa4d,0x9e2,0xa4b,0xa14,0xa3e,0x9b8,0x9d6,0x9dc],row[1:]):o.word(address,value)
  o.run(0x19f4 if side==0 else 0x1cea)
  expected.append([int(bool(o.word(0x9c8+side*6))),int(bool(o.word(0x9ca+side*6))),int(bool(o.word(0x9cc+side*6))),o.word(0xa4d),o.word(0x9b8)])
  cases.append(row)
with tempfile.TemporaryDirectory(prefix='av-ai-') as tmp:
 binary=pathlib.Path(tmp)/'probe'
 subprocess.run(['g++','-std=c++11','-Wall','-Wextra','-I'+str(ROOT/'gav'),str(ROOT/'gav/tests/original_ai_probe.cpp'),str(ROOT/'gav/OriginalMatch.cpp'),'-o',str(binary)],check=True)
 result=subprocess.run([str(binary)],input=''.join(' '.join(map(str,row))+'\n' for row in cases),text=True,capture_output=True,check=True)
 actual=[list(map(int,line.split())) for line in result.stdout.splitlines()]
 assert len(actual)==len(expected)
 for i,(want,got) in enumerate(zip(expected,actual)):
  if want!=got:
   print('First AI mismatch',i,'input',cases[i]);print('original',want);print('core    ',got);raise SystemExit(1)
print('4000 exact instruction-level AI cases passed (2000 each side)')
