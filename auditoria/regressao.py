import os, subprocess as sp, re, hashlib, struct
from pathlib import Path as P
# NOVA ALTERACAO [C01-C06, A07]: cada rodada recompila em um diretorio isolado.
import tempfile, shutil, json
raiz = P(__file__).resolve().parents[1]
pasta = P(tempfile.mkdtemp(prefix='regressao-'))
for arquivo in [*raiz.glob('*.c'), *raiz.glob('*.h'), raiz/'makefile']:
 shutil.copyfile(arquivo,pasta/arquivo.name)
os.chdir(pasta)
print('Evidencias:', pasta, flush=True)
registro = open('execucoes.jsonl','w',encoding='utf8')
os.environ.update(ASAN_OPTIONS='detect_leaks=1',UBSAN_OPTIONS='halt_on_error=1')
modo = "preparo"
def run(*args,rc=0):
 r=sp.run(args,capture_output=True,timeout=4)
 registro.write(json.dumps(dict(modo=modo,fonte=P("p.cc").read_text() if P("p.cc").exists() else None,comando=args,esperado=rc,retorno=r.returncode,stdout=r.stdout.hex(),stderr=r.stderr.decode(),timeout=4,asm=P('p.cc.asm').exists()))+'\n')
 registro.flush()
 assert r.returncode==rc and not r.stderr,(args,r)
 return r.stdout
def compile_src(src,rc=0):
 P('p.cc').write_text(src)
 P('p.cc.asm').write_text('incompleto')
 o=run('./compiler','p.cc',rc=rc).decode()
 assert P('p.cc.asm').exists()==(rc==0) and o.count('TABELA DE SIMBOLOS')==(0 if rc else 3),o
 return (P('p.cc.asm').read_text() if rc==0 else ''),o
def assemble(src='p.cc.asm',link=False):
 run('nasm','-f','elf64',src,'-o','p.o')
 if link: run('ld','-m','elf_x86_64','p.o','-o','p')
def inspect(a):
 labels=re.findall(r'^(\w+):',a,re.M)
 targets=re.findall(r'^(?:j\w+|call) (\w+)$',a,re.M)
 assert len(set(labels))==len(labels) and set(targets)<=set(labels)
 assert not re.search(r'^(jal|jr)\b',a,re.M)
ops=[('==','je'),('!=','jne'),('<','jl'),('>','jg'),('<=','jle'),('>=','jge')]
bs=[(f'if (x {op} 1) begin end',[j]) for op,j in ops]+[
 ('if (x < 1) begin end else begin end',['jl']),('while (x < 2) begin end',['jl']),
 ('if (x == 1) begin if (x != 2) begin end end',['je','jne']),
 ('while (x >= 1) begin while (x <= 2) begin end end',['jge','jle']),
 ('if (x < 1) begin end while (x > 2) begin end if (x == 3) begin end',['jl','jg','je'])]
fs=[
 ('int f(); begin f(); end int f() begin end',['label0'],['label0']),
 ('int f(int n); begin f(7); end int f(int n) begin end',['label0'],['label0']),
 ('int f(); begin f(); f(); end int f() begin end',['label0','label0'],['label0']),
 ('int f(); int g(); begin f(); g(); end int f() begin end int g() begin end',['label0','label1'],['label0','label1']),
 ('int f(); int g(); begin f(); end int f() begin g(); end int g() begin end',['label0','label1'],['label0','label1']),
 ('int f(); begin end int f() begin end',[],['label0']),
 ('int f(); int g(); begin g(); end int g() begin end int f() begin end',['label1'],['label1','label0'])]
cases=[
('begin end',0,''),('int x; float y; begin read x; write x; end',0,''),
('int x; int x; begin end',1,'ja declarada'),('int f(); int f(); begin end',1,'ja declarada'),
('begin f(); end',1,'nao declarada'),('int f(int x); begin f(); end',1,'incorreto'),
('int f(int x); begin f(1.5); end',1,'ARGUMENTO INVALIDO'),('begin end int f() begin end',1,'prototipada'),
('int x;',1,'268'),('begin',1,'Esperado END'),('begin write "a" end',1,'59'),
('begin then end',1,'Comando desconhecido'),('begin ! end',1,'Token lexico invalido'),
('int x; begin if (x < ) begin end end',1,'Expressao invalida'),
('int x; begin while (x < 1) begin write ; end end',1,'Comando incompleto'),
('int f(); begin end int f() begin',1,'Esperado END'),('int f(int x); begin f(',1,'Esperado argumento'),
('begin end read',1,'Tipo da')]
arith=[('+',2,3,5),('-',10,3,7),('-',3,10,-7),('*',2,3,6),('*',10,5,50),('*',-3,4,-12),('/',12,3,4),('/',7,2,3),('/',20,5,4),('/',-12,3,-4),('/',12,-3,-4)]
P('driver.c').write_text(r'''#include "gen.h"
extern FILE *output_file;
int main(int argc, char **argv){
 output_file=stdout;
 gen_preambule_code();
 puts("mov r12,rsp");
 if(argc==4){
  genNum(argv[2]); genNum(argv[3]);
  switch(argv[1][0]){
   case '+': genAdd(); break;
   case '-': genSub(); break;
   case '*': genMult(); break;
   case '/': genDiv(); break;
  }
  puts("pop r8");
 }else{
  puts("xor r8,r8");
  gen_jal_label_name("procedimento");
  puts("inc r8");
 }
 puts("cmp rsp,r12\njne falha\npush r8\nmov rsi,rsp\nmov edx,8\nmov edi,1\nmov eax,1\nsyscall\npop r8");
 gen_epilog_code();
 gen_label("falha");
 puts("mov edi,1\nmov eax,60\nsyscall");
 if(argc!=4){
  gen_label("procedimento");
  puts("mov r8,41");
  gen_jr_ra();
 }
 return 0;
}
''')
run('make','-B')
for mode,extra in [('normal',[]),('san',['-fsanitize=address,undefined','-fno-omit-frame-pointer','-fno-sanitize-recover=all','-no-pie'])]:
 modo=mode
 flags=['gcc','-g','-O1','-Wall','-Wextra',*extra]
 run(*flags,'lex.c','synt.c','symbols.c','gen.c','-o','compiler')
 run(*flags,'driver.c','symbols.c','gen.c','-o','driver')
 for i,(body,js) in enumerate(bs):
  a,_=compile_src('int x; begin '+body+' end')
  inspect(a)
  found=re.findall(r'^cmp rax,rbx\n(j\w+) (bool_label\d+)\nmov rcx,0\n\2:\nmov rax, rcx\npush rax$',a,re.M)
  assert [x for x,_ in found]==js and a.count('mov rcx,1\ncmp rax,rbx')==len(js)
  assemble()
  print(mode,'booleano',i+1,js)
 for i in (0,7):
  hashes=[]
  for n in range(5):
   a,_=compile_src('int x; begin '+bs[i][0]+' end')
   path=P(f'rep{i}-{n}.asm')
   path.write_bytes(P('p.cc.asm').read_bytes())
   hashes.append(hashlib.sha256(path.read_bytes()).hexdigest())
   assemble(str(path))
  assert len(set(hashes))==1
  print(mode,'hash',i,hashes[0])
 for i,(src,calls,defs) in enumerate(fs):
  a,_=compile_src(src); inspect(a)
  assert re.findall(r'^call (\w+)$',a,re.M)==calls
  _,after=a.split('mov rax, 60\nxor rdi, rdi\nsyscall\n')
  assert re.findall(r'^(label\d+):',after,re.M)==defs and after.count('ret\n')==len(defs)
  assemble(link=True); run('./p')
  print(mode,'procedimento',i+1,'rc 0')
 for op,x,y,result in arith+[('p',0,0,42)]:
  args=[op,str(x),str(y)] if op!='p' else []
  P('driver.asm').write_bytes(run('./driver',*args))
  assemble('driver.asm',True)
  actual,=struct.unpack('<q',run('./p'))
  assert actual==result
  print(mode,'isolado',x,op,y,actual)
 for i,(src,rc,msg) in enumerate(cases,1):
  a,out=compile_src(src,rc)
  assert msg in out and ('FALHA NA COMPILACAO' in out)==bool(rc)
  print(mode,'C02',i,rc)
 # NOVA ALTERACAO [EXTRA-LABEL]: variaveis, reservados e procedimentos coexistem.
 fonte='int label0; int str0; int boollabel0; int rax; int main; int f(); begin rax=1; main=rax; f(); end int f() begin end'
 a,_=compile_src(fonte); inspect(a); assemble(link=True); run('./p')
 assert compile_src(fonte)[0]==a

 # NOVA ALTERACAO [A05] [R.1]: inicializa dados na copia e observa o ramo tomado e RSP.
 for operador,predicado in zip([op for op,_ in ops], [int.__eq__,int.__ne__,int.__lt__,int.__gt__,int.__le__,int.__ge__]):
  for x,y in [(-2**63,2**63-1),(2**63-1,-2**63),(0,0)]:
   a,_=compile_src(f'int x; int y; begin if (x {operador} y+0) begin end end')
   a=a.replace('__var_x: dq 0',f'__var_x: dq {x}').replace('__var_y: dq 0',f'__var_y: dq {y}')
   a=a.replace('\n_start:', '\n_start:\nmov r12,rsp').replace('pop rax\ncmp rax, 0','pop rax\ncmp rsp,r12\njne erro\ncmp rax, 0')
   a=a.replace('jz label0','jz label0\nmov edi,1').replace('\nlabel0:', '\nlabel0:\nxor edi,edi')
   a=a.replace('xor rdi, rdi','').replace('section .data','erro: ud2\nsection .data')
   P('obs.asm').write_text(a)
   assemble('obs.asm',True); run('./p',rc=int(predicado(x,y)))
 for cond in ['z < 1','x < z','x < 1.2']:
  compile_src(f'int x; begin if ({cond}) begin end end',1)

 # NOVA ALTERACAO [A01] [2.2]: observa memoria final e equilibrio da pilha sem depender de WRITE.
 def observa(corpo,valor):
  a,_=compile_src('int a; int b; int c; begin '+corpo+' end')
  a=a.replace('\n_start:', '\n_start:\nmov r12,rsp').replace('mov rax, 60','cmp rsp,r12\njne erro\nmov eax,1\nmov edi,1\nlea rsi,[rel __var_a]\nmov edx,8\nsyscall\nmov rax, 60')
  P('obs.asm').write_text(a+'\nsection .text\nerro: ud2\n')
  assemble('obs.asm',True)
  assert struct.unpack('<q',run('./p'))==(valor,)
 for expr,valor in [('5',5),('1+2',3),('2+3*4',14),('(2+3)*4',20),('10-3-2',5),('20/5/2',2),('3-10',-7),('b',4),('b+2',6),('a+1',1)]:
  observa('b=4; a='+expr+';',valor)
 for cmd in ['z=1;','a=z;','a=1+;','a=(1;','a=1','a=1.5;','a=9223372036854775808;']:
  compile_src('int a; begin '+cmd+' end',1)

 # NOVA ALTERACAO [A05, A01] [R.1]: controle de fluxo com estado real e limite de tempo.
 for limite in [0,1,5,10000]:
  observa(f'a=0; while (a < {limite}) begin a=a+1; end',limite)
 for inicial,esperado in [(10,1),(2,2)]:
  observa(f'a={inicial}; if (a > 5) begin b=1; end else begin b=2; end a=b;',esperado)
 observa('while (b<3) begin c=0; while (c<4) begin a=a+1; c=c+1; end b=b+1; end',12)
 observa('if (b==0) begin while (b<3) begin if (b!=1) begin a=a+1; end b=b+1; end end',2)
 observa('if (b==0) begin if (c==0) begin a=4; end end',4)

 run(*flags,'-I.',str(raiz/'auditoria/tabelas.c'),'symbols.c','gen.c','-o','api')
 saida=run('./api')
 assert b'.label: label' in saida and b'primeiro' in saida

 # NOVA ALTERACAO [A02, A03, A08, A09, M01]: exercita assinaturas e separadores.
 for fonte in ['int f(int x int y); begin end','int f(int x,); begin end','int f(int); begin end',
               'int f(int x,int x); begin end','int x; int f(int x); begin end','int f(int x); int g(int x); begin end',
               'int f(); begin f(); end','int f(); begin end int f() begin end int f() begin end',
               'int f(); begin end float f() begin end','float y; int f(int x); begin end int f(float y) begin end',
               'int f(int x); begin end int f(int y) begin end','int f(int x); begin f(1,); end',
               'int f(int x,int y); begin f(1 2); end','int f(int x,int y); begin f(1,,2); end',
               'int f('+','.join('int x'+str(i) for i in range(9))+'); begin end']:
  compile_src(fonte,1)
 assinatura='int f('+','.join('int x'+str(i) for i in range(8))+')'
 a,_=compile_src(assinatura+'; begin f(1,2,3,4,5,6,7,8); end '+assinatura+' begin end')
 assemble(link=True); run('./p')
 compile_src('int f(); begin end')

 # NOVA ALTERACAO [A06] [R.1]: entrada redirecionada, saida exata, erros e ABI de procedimentos.
 def entrada_saida(src,entrada,esperado,rc=0):
  compile_src(src); assemble()
  run('gcc','-Wall','-Wextra','-Wl,-z,noexecstack','-no-pie','p.o',str(raiz/'runtime/io.c'),'-o','p')
  r=sp.run(['./p'],input=entrada.encode(),capture_output=True,timeout=4)
  assert (r.returncode,r.stdout)==(rc,esperado.encode()),r
  assert bool(r.stderr)==bool(rc)
  registro.write(json.dumps(dict(modo=modo,fonte=src,entrada=entrada,stdout=r.stdout.hex(),esperado=esperado,rc=r.returncode,stderr=r.stderr.decode()))+'\n')
 for v in ['0','-5','42','-9223372036854775808','9223372036854775807']:
  entrada_saida('int a; begin read a; write a; end',v,v)
 for v in ['','abc','9223372036854775808','1abc']:
  entrada_saida('int a; begin read a; write a; end',v,'',1)
 for tipo,v in [('float','-2.25'),('float','1.5'),('char','K'),('string','a'*511)]:
  entrada_saida(f'{tipo} a; {tipo} b; begin read a; b=a; write b; end',v,v)
 entrada_saida('string s; begin read s; end','a'*512,'',1)
 entrada_saida('float f; char c; string s; begin f=3.14; c=\'B\'; s="abc"; write f; write c; write s; write "!"; end','','3.14Babc!')
 entrada_saida('int a; int f(); begin read a; f(); end int f() begin while (a>0) begin write a; a=a-1; end end','3','321')
 entrada_saida('int a; char c; begin read a; read c; if (a==4) begin write c; end end','4 K','K')
 for fonte in ['string a; begin a=string; end','char a; begin a=char; end','begin write string; end','"x" v; begin end']:
  compile_src(fonte,1)

 entrada_saida('int f(int x,int y); begin x=2; y=4; f(y,x+1); end int f(int x,int y) begin write x; write y; end','','43')
 entrada_saida('int f(string x,string y); begin x="um"; y="dois"; f(y,x); end int f(string x,string y) begin write x; write y; end','','doisum')
 entrada_saida('int f(float x,char c,string s); int g(char z); begin f(1.5,\'A\',"oi"); end int g(char z) begin write z; end int f(float x,char c,string s) begin write x; g(c); write s; end','','1.5Aoi')

 # NOVA ALTERACAO [M03]: ultimo token em sucesso, erro lexico e falha na abertura da saida.
 for fonte in ['int '+('x'*31)+'; begin end','int '+('x'*32)+'; begin end','begin write "abc']:
  compile_src(fonte,0 if 'x'*31+';' in fonte and 'x'*32 not in fonte else 1)
 P('sem.cc').write_text('begin end')
 P('sem.cc.asm').mkdir(exist_ok=True)
 assert b'Assembly' in run('./compiler','sem.cc',rc=1)

 # NOVA ALTERACAO [R.1]: exemplos originais, sem edicao, e caminhos adicionais da gramatica.
 entrada_saida((raiz/'code.cc').read_text(),'','')
 entrada_saida((raiz/'sorte1.cc').read_text(),'2','Outro30ComputacaoA15')
 for fonte in ['int f(int x','int f(int x); int a; begin f(a',
               'int f(int x); begin f(1) end','int f(); begin end int f()',
               assinatura+'; begin f(1,2,3,4,5,6,7,8,9); end',
               'int f(); int f; begin end','int f; int f(); begin end']:
  compile_src(fonte,1)
