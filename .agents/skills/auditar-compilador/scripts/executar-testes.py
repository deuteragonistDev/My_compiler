#!/usr/bin/env python3
"""Executa fixtures ja criadas pelo auditor; nao julga conformidade."""
import argparse, hashlib, json, os, resource, shutil, subprocess, tempfile
from pathlib import Path

BASE = Path('/tmp/audit')

def limit():
    resource.setrlimit(resource.RLIMIT_FSIZE, (4*1024*1024, 4*1024*1024))

def run(cmd, cwd, name, env=None):
    with (cwd/(name+'.stdout')).open('wb') as out, (cwd/(name+'.stderr')).open('wb') as err:
        rc = subprocess.run(['timeout','-k','1','5',*cmd], cwd=cwd, stdin=subprocess.DEVNULL,
                            stdout=out, stderr=err, env=env, preexec_fn=limit).returncode
    return {'command':cmd, 'exit':rc, 'timeout_or_killed':rc in (124,137),
            'stdout':str(cwd/(name+'.stdout')), 'stderr':str(cwd/(name+'.stderr'))}

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--mode', choices=['normal','sanitizer'], required=True)
    p.add_argument('--pattern', default='*.cc')
    p.add_argument('--repeat', type=int, default=1)
    a=p.parse_args()
    if not 1 <= a.repeat <= 20: p.error('repeat deve estar entre 1 e 20')
    binary=BASE/'bin'/('compiler-'+a.mode)
    if not binary.is_file(): p.error(f'binario ausente: {binary}')
    cases=sorted(f for f in (BASE/'t').glob(a.pattern) if f.is_file())
    if not cases: p.error('nenhuma fixture encontrada; crie os casos primeiro')
    dest=Path(tempfile.mkdtemp(prefix=a.mode+'-',dir=BASE/'results'))
    env=os.environ.copy()
    if a.mode=='sanitizer':
        env.update(ASAN_OPTIONS='detect_leaks=1:halt_on_error=1',UBSAN_OPTIONS='halt_on_error=1:print_stacktrace=1')
    records=[]
    for case in cases:
        for i in range(1,a.repeat+1):
            cwd=dest/(case.stem+f'-{i}'); cwd.mkdir()
            inp=cwd/case.name; shutil.copyfile(case,inp)
            r={'case':case.name,'repeat':i,'mode':a.mode,'compiler':run([str(binary),inp.name],cwd,'compiler',env)}
            asm=cwd/(inp.name+'.asm')
            r['asm_generated']=asm.is_file()
            if asm.is_file():
                r.update(asm=str(asm),sha256=hashlib.sha256(asm.read_bytes()).hexdigest())
                if shutil.which('nasm'):
                    r['nasm']=run(['nasm','-f','elf64',asm.name,'-o','result.o'],cwd,'nasm')
                else: r['nasm']='Nao verificado: NASM ausente'
            records.append(r)
            print(json.dumps(r,ensure_ascii=False),flush=True)
    (dest/'resultados.json').write_text(json.dumps(records,indent=2,ensure_ascii=False)+'\n',encoding='utf-8')
    print('RESULTADOS='+str(dest))

if __name__=='__main__': main()
