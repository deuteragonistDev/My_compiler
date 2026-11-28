# Contrato de desenvolvimento da Parte 2

## Linha de base

A referência da Parte 1 é `a3d2337` em `jaoza/minha-versao`. O commit `3417871` acrescenta o enunciado da Parte 2. O relatório da referência registra 173 cenários distintos e 402 execuções aprovadas nas duas configurações da matriz. Os testes, as entradas e os exemplos da Parte 1 permanecem nos caminhos originais. O ponto de entrada da versão fica em `auditoria/parte1`; os testes específicos da Parte 2 ficam neste diretório.

Na raiz do projeto, inicie um contêiner novo para que a cópia compilada pelo checklist corresponda ao checkout:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\auditoria\iniciar.ps1
$c = 'nome informado em CONTAINER'
docker exec $c python3 /projeto/auditoria/parte1/executar.py
powershell -NoProfile -ExecutionPolicy Bypass -File .\auditoria\encerrar.ps1 -Container $c
```

A regressão usa GCC, NASM ELF64 e Linux x86-64. Ela inclui execução de programas, verificação de saídas, repetibilidade e compilação instrumentada com ASan, UBSan e detecção de vazamentos. Um retorno diferente de zero de qualquer bateria reprova a rodada.

## Arquitetura pretendida

O enunciado da Parte 2 apresenta MIPS, passagem em `$a0` e `$a1`, retorno em `$v0` e preservação de `$fp` e `$ra`. MIPS é o alvo pretendido. A linha de base continua exercitando o backend NASM.

| Decisão pendente | O que precisa ser definido antes da geração de código |
|---|---|
| Largura dos inteiros | Conciliar o inteiro assinado de 64 bits da Parte 1 com as operações de palavra do exemplo MIPS. |
| Ambiente de execução | Confirmar o simulador usado em aula ou a toolchain Linux MIPS, incluindo dialeto, E/S e forma de avaliar o resultado. |
| Convenção de chamada | Especificar quem copia argumentos dos registradores para os slots lidos via `$fp`, argumentos excedentes, alinhamento e preservação de registradores. |
| Retornos | Definir como transportar inteiro, caractere, float e string, inclusive a propriedade do buffer de string e os valores maiores que uma palavra. |
| Regras do fonte | Confirmar a assinatura de `main`, o posicionamento das declarações locais e a regra de retorno nos caminhos de término normal. |

As TSLs da etapa E2 são metadados de compilação. A definição de offsets concretos, a alocação por ativação e a integração das regras de escopo ao parser pertencem às etapas seguintes.
