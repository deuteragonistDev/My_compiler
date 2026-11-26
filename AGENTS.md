# Orientações do projeto My_compiler

## Comunicação e código
- Responda em português brasileiro, com linguagem técnica e objetiva.
- Preserve a estrutura e os padrões do código C existentes.
- Faça comentários pontuais, especialmente entradas e saídas de funções.
- Respeite o enunciado; não invente requisitos nem mude a arquitetura sem autorização.
- Analise o código antes de modificá-lo. Não faça refatorações fora da tarefa.
- Informe evidências, arquivos alterados e testes realmente executados.

## Ambiente
- Windows / PowerShell; Docker Desktop em modo Linux para GCC, Make e NASM.
- Não instale dependências no host nem altere configurações globais sem autorização.
- Não faça commit, push, reset destrutivo ou exclusão de arquivos sem solicitação.
- Preserve mudanças locais e não exponha credenciais.

## Auditoria
- Quando solicitada auditoria completa do compilador, use `$auditar-compilador`.
- Auditoria é somente leitura dos fontes; utilize cópia isolada no Docker.
- Relatórios anteriores são hipóteses, não evidências. Não corrija bugs durante auditorias.
- Instruções detalhadas estão em `.agents/skills/auditar-compilador/SKILL.md`.
- Só altere código quando a tarefa solicitar implementação ou correção explicitamente.
