---
name: auditar-compilador
description: Audita o My_compiler em C quanto ao enunciado UFMT, protótipos, chamadas, implementação de funções, bugs, regressões e NASM. Use quando o usuário pedir auditoria ou relatório de conformidade; não use para corrigir código.
---

# Auditoria somente leitura

Entregue exclusivamente `RELATORIO_AUDITORIA.md` na raiz do repositório (se já existir, solicite autorização para sobrescrever ou escolha outro nome informado ao usuário). Escreva em pt-BR. Não altere fontes, testes originais, makefile, configurações, Git ou relatórios anteriores. Não instale ferramentas sem autorização. Não aceite relatórios antigos como prova. Cada afirmação deve citar arquivo:linha, trecho curto e/ou teste realmente executado. Sem evidência: Não verificado. Não sugira estilo, arquitetura nova ou funcionalidades fora dos requisitos.

## Referências obrigatórias (relativas a esta Skill)
- `references/projeto.md`: ambiente, fatos a verificar e backend.
- `references/requisitos.md`: checklist e ambiguidades.
- `references/hipoteses.md`: H1–H12; reproduza antes de concluir.
- `references/casos-de-teste.md`: T01–T20 e variantes.
- `references/modelo-relatorio.md`: nove seções e critérios.

## Procedimento
1. Leia as referências, identifique a raiz real e registre `git status --short` e, se houver, `git rev-parse HEAD`. Não confunda commit com arquivos locais não commitados. Verifique se Docker está ativo e a imagem compiler-audit existe. Se ausente, peça autorização para construir via Dockerfile; não instale pacotes no host.
2. A partir da raiz, execute `powershell -NoProfile -File .\auditoria\iniciar.ps1` (se a política impedir, solicite execução manual ou aprovação de bypass apenas no processo; não altere política global). Capture o nome único impresso como `CONTAINER=...`; em PowerShell use `$c = 'nome-retornado'`. Use `docker exec $c ...` em todos os passos de compilação/teste; não monte outros diretórios, não use rede, privileged ou docker socket. Se o Docker estiver bloqueado pela sandbox, solicite aprovação específica ou registre o bloqueio.
3. Execute `docker exec $c bash /tmp/audit/compilar.sh`. Leia `/tmp/audit/logs/` com docker exec. Confirme o Makefile, fontes e flags; caso a compilação direta de diagnóstico/sanitizadores precise de outras flags, adapte comandos somente no container e registre. Não utilize binário antigo. A preparação conserva CRLF até o primeiro build.
4. Leia os fontes originais (sem editar) ou use `docker exec $c nl -ba /tmp/audit/src/arquivo.c`. Investigue todos os requisitos, ambiguidades e hipóteses. Confira se o enunciado oficial está disponível; caso não esteja, use o checklist fornecido e explicite a limitação.
5. Materialize os casos T01–T20 completos conforme a gramática observada em `/tmp/audit/t/`, dentro do container. Para criar arquivos multiline no PowerShell, envie texto via stdin (`docker exec -i $c sh -c 'cat > /tmp/audit/t/T01-feliz.cc'`), com here-string; confira encoding e conteúdo. Não crie fixtures no host durante a auditoria. T18 copia os exemplos originais. Execute `docker exec $c python3 /tmp/audit/executar-testes.py --mode normal` e `--mode sanitizer`; para T20 use `--pattern 'T14*.cc' --repeat 5` e T16 de forma análoga. Execute extras para cobrir H1–H12. Cada execução registra evidências em diretório exclusivo; leia os logs completos relevantes. Não execute diretamente binários gerados pelo compilador fora do container. NASM não é prova de execução correta.
6. Investigue avisos, timeouts, retornos, asm e sanitizadores; diferencie falhas de ambiente. Reproduza resultados instáveis e cubra variantes. Não considere teste aprovado apenas pelo código de saída. Classifique cada hipótese e requisito; não invente resultados se um passo falhar. Não resolva ambiguidades do enunciado por conta própria.
7. Gere o relatório nas nove seções prescritas, com cálculo, cobertura e IDs. Inclua comandos e entradas reproduzíveis (ou pequenos trechos suficientes), stdout/stderr relevantes e vereditos, pois os arquivos temporários serão removidos. Não grave logs extras no host.
8. Verifique `git status --short` novamente e compare com o inicial, conferindo que os fontes não mudaram (se possível, registre hashes antes/depois). A montagem Docker somente leitura protege do container, não das edições do próprio Codex.
9. Ao terminar ou falhar, execute `powershell -NoProfile -File .\auditoria\encerrar.ps1 -Container $c` somente para o container criado nesta sessão. Não apague imagens nem containers de outras sessões. Preserve o relatório. Responda em até 5 linhas: conformidade, cobertura, bugs por prioridade e caminho; indique bloqueios relevantes.
