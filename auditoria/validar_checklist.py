"""NOVA ALTERACAO [R.1]: verifica as evidências T01–T20 no contêiner de auditoria."""
import json
import subprocess
from pathlib import Path

base = Path('/tmp/audit')
raiz = Path(__file__).resolve().parent.parent
casos = json.loads((raiz / 'auditoria/casos-checklist.json').read_text())
for nome, fonte in casos.items():
    arquivo = base / 't' / (nome + '.cc')
    if nome.startswith('T18-'):
        arquivo.write_bytes((raiz / (nome.split('-')[1] + '.cc')).read_bytes())
    else:
        arquivo.write_text(fonte)

subprocess.run(['bash', str(base / 'compilar.sh')], check=True)
subprocess.run(['gcc', '-O1', '-g', '-Wall', '-Wextra', '-fsanitize=address,undefined',
                '-fno-sanitize-recover=all', '-fno-omit-frame-pointer', '-no-pie',
                'lex.c', 'synt.c', 'gen.c', 'symbols.c', '-lm', '-o',
                str(base / 'bin/compiler-sanitizer')], cwd=base / 'src', check=True)

for modo in ['normal', 'sanitizer']:
    for padrao, vezes in [('T*.cc', 1), ('T14*.cc', 5), ('T16*.cc', 5)]:
        resumo = subprocess.check_output(
            ['python3', str(base / 'executar-testes.py'), '--mode', modo,
             '--pattern', padrao, '--repeat', str(vezes)], text=True)
        diretorio = Path(resumo.split('RESULTADOS=')[-1].strip())
        resultados = json.loads((diretorio / 'resultados.json').read_text())
        assert len(resultados) == (len(casos) if vezes == 1 else vezes)
        for resultado in resultados:
            nome = resultado['case']
            valido = nome[:3] in ('T01', 'T06', 'T12', 'T14', 'T15', 'T16', 'T17', 'T18')
            compilador = resultado['compiler']
            assert compilador['exit'] == int(not valido), resultado
            assert resultado['asm_generated'] == valido, resultado
            assert not Path(compilador['stderr']).read_bytes(), resultado
            if not valido:
                assert b'[ERRO]' in Path(compilador['stdout']).read_bytes(), resultado
                continue
            assert resultado['nasm']['exit'] == 0, resultado
            if vezes == 1:
                pasta = Path(resultado['asm']).parent
                subprocess.run(['gcc', '-no-pie', '-Wl,-z,noexecstack', 'result.o',
                                str(raiz / 'runtime/io.c'), '-o', 'prog'], cwd=pasta, check=True)
                entrada, esperado = b'', b''
                if nome.startswith('T17'):
                    entrada, esperado = b'3 2.5 oi X', b'32.5oiX'
                elif 'sorte1' in nome:
                    entrada, esperado = b'2', b'Outro30ComputacaoA15'
                processo = subprocess.run(['./prog'], cwd=pasta, input=entrada,
                                          capture_output=True, timeout=4)
                assert (processo.returncode, processo.stdout, processo.stderr) == (0, esperado, b''), nome
        if vezes > 1:
            assert len({r['sha256'] for r in resultados}) == 1
        print(modo, padrao, len(resultados), diretorio)
