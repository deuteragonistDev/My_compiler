"""Executa as duas baterias originais da Parte 1 no contêiner de auditoria."""
from pathlib import Path
import subprocess
import sys

# NOVA ALTERACAO [E0]: mantém os caminhos e os oráculos históricos da Parte 1.
auditoria = Path(__file__).resolve().parents[1]
for bateria in ("regressao.py", "validar_checklist.py"):
    subprocess.run([sys.executable, str(auditoria / bateria)], check=True)
