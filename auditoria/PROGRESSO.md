# Registro incremental

Base limpa em `2750010`, branch `jaoza/minha-versao`. O enunciado local termina na gramática de protótipos. Para os demais itens usamos o checklist da auditoria e a arquitetura x86-64 definida para o projeto. Escopo global, procedimentos sem retorno.

## Etapa 0

Execute `python3 /projeto/auditoria/regressao.py` no contêiner criado por iniciar.ps1. A suíte copia os fontes para um diretório temporário e registra comandos, resultados e saídas em execucoes.jsonl. ASan/UBSan ativos na segunda configuração, detecção de vazamentos suspensa até M03. Cobertura de base: 18 casos C02, seis operadores, controle aninhado, cinco repetições de IF e WHILE, sete procedimentos, onze operações e prova isolada de retorno/pilha. Colisão label0 reproduzida. Pendências funcionais incluem operandos, atribuição, assinaturas, tabelas e E/S.

GCC -O1 sinalizou b2 possivelmente não inicializada em E, T e F. O curto-circuito impede a leitura no caminho de falha. Revisão prevista em A04.

Etapa 1 — inteiros de 64 bits com sinal (largura não prescrita). Testados os seis operadores com extremos, igualdade, variáveis e RSP. Fatores float rejeitados em expressões inteiras.

Etapa 2 — atribuições inteiras geram armazenamento em memória. Testes observam oito bytes assinados e verificam RSP, precedência, associatividade e rejeições.

Etapa 3 — controle de fluxo validado em execução, inclusive o laço de 10.000 iterações, blocos aninhados e ambos os ramos. Somente testes.

Etapa 4 — testes diretos de API cobrem 4096 variáveis, 64 strings, 64 funções, índices, contagens -1/0/8/9, impressão e reinicialização.

Etapa 5 — protótipos não utilizados permitidos. Chamadas verificam tipo por posição; implementações exigem nomes e tipos do protótipo, pois os parâmetros são globais. Colisões, definições duplicadas e chamadas sem corpo são erros. GCC sem avisos em -O1.

Etapa 6 — VAR_ASM separa dados nomeados pelo usuário de labels internos e registradores. Constantes usam __str. O léxico só aceita letra inicial e alfanuméricos. A colisão histórica passou a ser teste positivo com execução e repetibilidade.

Etapa 7 — INT int64, FLOAT binary64, CHAR um byte e STRING 511 bytes + NUL. Literais respeitam o limite léxico de 32 bytes do token. READ consome uma palavra por leitura, WRITE imprime sem separador e descarrega stdout. Com E/S: nasm -f elf64 fonte.asm -o fonte.o e gcc -no-pie -Wl,-z,noexecstack fonte.o runtime/io.c -o programa. Sem E/S continua possível ligar com ld. Expressões aritméticas são inteiras conforme synt.h. Não há operadores reais no checklist.

Etapa 8 — o checklist não pontua transporte de valores separadamente, mas sorte1.cc usa msg e nota no corpo de exibir. Para essa semântica, os argumentos são avaliados antes da escrita dos parâmetros globais. Strings são copiadas, inclusive em permutações. O escopo global não fornece ativações locais recursivas.

Etapa 9 — getToken transfere propriedade ao parser. match libera o consumido; main libera o último e fecha a entrada mesmo quando fopen da saída falha. Tabelas estáticas copiam nomes; value é emprestado na API e NULL no parser. Toda a regressão executada com detect_leaks=1.

Etapa 10 — 173 cenários distintos, 402 execuções de caso, 250 montagens e 188 execuções ELF na matriz consolidada. Exemplos originais conferidos byte a byte na saída; checklist e hipóteses em RELATORIO_AUDITORIA.md. Histórico de hashes e limitações no relatório. Para reproduzir, execute regressao.py e validar_checklist.py dentro do contêiner recém-preparado.
