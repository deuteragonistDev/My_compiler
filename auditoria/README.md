# Auditoria do My_compiler com Codex e Docker

## Instalação
Copie `.agents/`, `auditoria/` e `AGENTS.md` para a raiz do repositório. Se já houver AGENTS.md ou arquivos com mesmo nome, mescle manualmente; não sobrescreva sem revisar. O README original permanece intacto. O checklist veio do prompt do usuário, não de uma leitura independente do enunciado oficial.

No PowerShell, na raiz do projeto:

```powershell
docker desktop start
docker info
docker build -t compiler-audit -f auditoria/Dockerfile auditoria
docker run --rm compiler-audit gcc --version
docker run --rm compiler-audit nasm -v
codex
```

A construção da imagem usa rede para instalar ferramentas apenas dentro da imagem. A auditoria roda sem rede, como usuário não root, com fonte montada somente leitura, sem docker socket, limites de CPU, RAM e processos. Isso não substitui as permissões do Codex nem constitui isolamento absoluto.

No Codex:

```text
$auditar-compilador Execute a auditoria completa conforme a skill. Não modifique os fontes. Gere RELATORIO_AUDITORIA.md.
```

Se a Skill não for listada, reinicie o Codex na raiz e use `/skills` se disponível; alternativamente peça explicitamente para ler `.agents/skills/auditar-compilador/SKILL.md` e seguir as referências.

## Uso manual para verificar a infraestrutura (opcional)

```powershell
powershell -NoProfile -File .\auditoria\iniciar.ps1
# Substitua pelo nome CONTAINER= retornado, sem o prefixo CONTAINER=
$c = 'compiler-audit-xxxxxxxxxxxx'
docker exec $c bash /tmp/audit/compilar.sh
docker exec $c ls -l /tmp/audit/logs
powershell -NoProfile -File .\auditoria\encerrar.ps1 -Container $c
```

Se a política do PowerShell impedir a execução e você já revisou os scripts, use `powershell -NoProfile -ExecutionPolicy Bypass -File ...` apenas para aquele processo. Não altere política global nem desative a sandbox do Codex. Não use aprovação permanente ampla para Docker.

Os testes são especificações em Markdown. A skill cria os casos completos no container a partir da gramática real; o runner reutiliza fixtures materializadas na sessão, captura evidências e não decide aprovação. Não há fixtures oficiais completas no prompt; portanto não inventamos programas prontos como se validados fossem. Para reaproveitar entradas entre sessões, após validar a gramática você pode autorizar uma etapa separada de preparação para salvar fixtures no repositório e adaptar o script de cópia. Durante auditoria apenas o relatório é gravado no host. Logs temporários serão removidos junto com o container; registre evidências e comandos no relatório.

Os scripts assumem fontes e makefile na raiz e um executável `compiler` gerado pelo make. O diagnóstico GCC direto usa todos os `.c` da raiz e `-lm`; confira dependências e flags reais. Não são resultados da auditoria. Se o ambiente falhar, relate o bloqueio em vez de inventar resultados.

## Próximos passos
- Revisar o relatório antes de corrigir.
- Abrir nova sessão para corrigir somente IDs autorizados.
- Rodar novamente a skill após as correções (use outro nome de relatório se quiser preservar o anterior).
