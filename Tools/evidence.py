#!/usr/bin/env python3
import csv
import hashlib
import json
import math
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'QA/simulation'
SRC = ROOT / 'Source/SkyRift/Private'


def require(ok, message):
    if not ok:
        raise ValueError(message)


def sha(path):
    digest = hashlib.sha256()
    with path.open('rb') as stream:
        for chunk in iter(lambda: stream.read(1024*1024), b''):
            digest.update(chunk)
    return digest.hexdigest()


def read(path):
    return json.loads(path.read_text(encoding='utf-8'))


def write(path, data):
    text = json.dumps(data, ensure_ascii=False, indent=2, allow_nan=False)
    with tempfile.NamedTemporaryFile('w', encoding='utf-8', dir=path.parent, delete=False) as out:
        out.write(text+'\n')
    Path(out.name).replace(path)


COMPILER = ['xcrun', 'clang++'] if sys.platform == 'darwin' else ['clang++']
EXE = '.exe' if sys.platform == 'win32' else ''


def msvc(src, exe):
    subprocess.run(['cl.exe', '/nologo', '/std:c++20', '/EHsc', '/O2', '/utf-8', '/fp:precise',
                    '/I'+str(SRC), '/I'+str(ROOT/'Tools'), str(src), '/Fe:'+str(exe)],
                   cwd=exe.parent,check=True)


def compile_tests(tmp):
    binary = tmp/('CombatTest'+EXE)
    if sys.platform == 'win32':
        msvc(ROOT/'Tools/CombatTest.cpp', binary)
        return binary
    subprocess.run([*COMPILER,'-std=c++20','-Wall','-Wextra','-Werror','-O2',
                    '-I'+str(SRC),'-I'+str(tmp),str(ROOT/'Tools/CombatTest.cpp'),'-o',str(binary)],check=True)
    return binary


def replay(exe,*args):
    run = subprocess.run([exe,*map(str,args)], text=True, capture_output=True, timeout=30)
    require(run.returncode==0, run.stderr.strip()+' '+run.stdout[-450:])
    return [json.loads(row) for row in run.stdout.splitlines()]


def regression(exe):
    rows = replay(exe)
    require(len(rows)==24,'missing full cycles or input cases')
    for hz in (20,30,60,120):
        group = [r for r in rows if r['hz']==hz]
        require([r['case'] for r in group]==['rift','miss','rift','miss','rift','controls'],'route order')
        # The same choices on the same clock must produce the same result after a retry.
        for first,last in ((0,2),(0,4),(1,3)):
            require({**group[first],'cycle':0}=={**group[last],'cycle':0},'nondeterministic retry')
    for route in ('rift','miss'):
        subset = [r for r in rows if r['case']==route]
        for key in ('planet','seal'):
            require(len({r[key] for r in subset})==1,'result depends on simulation Hz: '+key)
        for key in ('finish_s','phase2_s'):
            values=[r[key] for r in subset]
            require(max(values)-min(values)<1.9,'timing drift: '+key)
        counts=[r['hits'] for r in subset]
        require(max(counts)-min(counts)<=2,'hit count depends too strongly on frequency')
    return rows


def stats(values):
    ordered=sorted(values)
    require(ordered and all(math.isfinite(t) and t>0 for t in values),'empty or invalid sample')
    return {'frames':len(values),'mean_ms':math.fsum(values)/len(values),'max_ms':ordered[-1],
            **{f'p{q}_ms':ordered[math.ceil(q*len(values)/100)-1] for q in (50,95,99)}}


def replay_controls(exe,tmp):
    """Generate a throwaway input fixture from this revision of Playthrough.h."""
    generator=tmp/('inputs'+EXE)
    source=r'''
#include "Playthrough.h"
#include <cstdio>
int main() {
    rift::Duel d;
    rift::Playthrough inputs;
    std::puts("frame,seconds,keys,frame_ms,png,dx,dy");
    for (int i=-1;i<33*60;++i) {
        float x=0,y=0;
        const auto mask=inputs.action(d,i,60,false,x,y);
        std::printf("%d,%.8f,%u,,,%.9g,%.9g\n",i,i/60.,mask,x,y);
        d.look(x,y);
        d.step(1./60.,mask);
    }
}
'''
    if sys.platform == 'win32':
        fixture=tmp/'inputs.cpp'
        fixture.write_text(source,encoding='utf-8')
        msvc(fixture,generator)
    else:
        subprocess.run([*COMPILER,'-std=c++20','-Wall','-Wextra','-Werror','-O2',
                        '-I'+str(SRC),'-I'+str(ROOT/'Tools'),'-x','c++','-','-o',str(generator)],
                       input=source,text=True,check=True)
    original=subprocess.check_output([generator],text=True,timeout=10).splitlines()
    test=tmp/'inputs.csv'
    test.write_text('\n'.join(original)+'\n')
    replay(exe,test,60,'rift')
    for change in ('truncation','wrong_route','changed_keys'):
        lines=original.copy()
        if change=='truncation':
            lines=lines[:600]
        elif change=='changed_keys':
            index=2+21*60
            fields=lines[index].split(',')
            fields[2]=str(int(fields[2])^128)
            lines[index]=','.join(fields)
        test.write_text('\n'.join(lines)+'\n')
        try:
            replay(exe,test,60,'miss' if change=='wrong_route' else 'rift')
        except ValueError as exc:
            require('CSV frame' in str(exc) or 'CSV scenario mismatch' in str(exc),'unexpected rejection')
        else:
            raise ValueError('replay accepted '+change)


def main():
    require(not OUT.is_symlink(),'unexpected output symlink')
    OUT.mkdir(exist_ok=True,parents=True)
    sources=[SRC/'SkyDuel.h',ROOT/'Tools/CombatTest.cpp',ROOT/'Tools/Playthrough.h',Path(__file__).resolve()]
    hashes={str(p.relative_to(ROOT)):sha(p) for p in sources}
    with tempfile.TemporaryDirectory(dir=OUT) as directory:
        tmp=Path(directory)
        exe=compile_tests(tmp)
        rows=regression(exe)
        replay_controls(exe,tmp)
    write(OUT/'report.json',dict(runtime='standalone-logic-replay',sources=hashes,tests=rows))
    print('20 complete fights, 4 input suites and 3 negative replay controls passed. Report:',OUT/'report.json')

if __name__=='__main__':
    main()
