"""Lint of the retail maps: byte-equal code can still call an SDK function by a wrong name. Run from the root."""
import collections
import json
import re
from pathlib import Path
ref=collections.defaultdict(set)
for f in ('symbols.main.us.txt',):
    for l in open('reference/ff7-decomp/config/'+f):
        m=re.match(r'\s*(\w+)\s*=\s*(0x\w+)',l)
        if m: ref[int(m[2],16)].add(m[1])
byname={n:a for a,s in ref.items() for n in s}
d=json.load(open('configs/retail/USA.json')); bad=collections.defaultdict(set)
for s,u in d['units'].items():
    for g in u.get('groups',[u]):
        for n,a in g['addresses'].items():
            a=int(a,16)
            if n[0]!='.' and n in byname and byname[n]!=a and a<0x800a0000: bad[(n,hex(a),tuple(ref.get(a,())),hex(byname[n]))].add(s)
            if n[0]!='.' and 0x80034000<=a<0x80048000 and ref.get(a) and n not in ref[a] and not all(re.match(r'^(D|func|jtbl)_[0-9A-Fa-f]+$', r) for r in ref[a]): bad[(n,hex(a),tuple(ref[a]),'')].add(s)
for k,s in sorted(bad.items()): print(k,len(s),sorted(s)[:3])

# One name bound to two addresses.
for v in 'USA JP JP_INT PAL PAL_DE PAL_FR PAL_ES'.split():
    p=json.load(open(f'configs/retail/{v}.json')); d=collections.defaultdict(lambda:collections.defaultdict(list))
    for s,u in p['units'].items():
        for g in u.get('groups',[u]):
            for n,a in g['addresses'].items():
                if n[0]!='.': d[n][a].append(s)
    # one name, more addresses in the fixed address range (EXE)
    for n,x in d.items():
        ex=[a for a in x if int(a,16)<0x800a0000]
        if len(x)>1 and len(ex)>=1 and n!='_gp': print(v,n,{a:q[:3] for a,q in x.items()})
