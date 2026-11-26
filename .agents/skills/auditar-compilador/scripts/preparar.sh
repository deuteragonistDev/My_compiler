#!/usr/bin/env bash
set -euo pipefail
cd /tmp/audit
mkdir -p src t logs results bin
# Apenas fontes/entradas de topo esperados; copie dependencias adicionais se o makefile exigir.
find /projeto -maxdepth 1 -type f \( -name '*.c' -o -name '*.h' -o -name '*.cc' -o -iname 'makefile' \) -exec cp -- {} src/ \;
if [[ ! -f src/makefile && ! -f src/Makefile ]]; then echo 'Makefile nao encontrado' >&2; exit 1; fi
cp /projeto/.agents/skills/auditar-compilador/scripts/{compilar.sh,executar-testes.py} .
# Scripts podem chegar com CRLF por causa do Git no Windows.
sed -i 's/\r$//' compilar.sh executar-testes.py
printf 'Copia pronta: /tmp/audit/src\n'
