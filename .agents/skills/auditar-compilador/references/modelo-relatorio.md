# FORMATO OBRIGATÓRIO DO RELATÓRIO (`RELATORIO_AUDITORIA.md`)

```
# Relatório de Análise do Compilador

## 1. Resumo executivo
- % aproximado de requisitos atendidos (Implementado = 1, Parcial = 0,5, Ausente = 0; mostre a conta)
- Contagem: Implementados / Parciais / Ausentes / Não verificados
- Contagem de bugs por prioridade
- Veredito em 3 linhas: o programa entregue cumpre o trabalho? O que impede?

## 2. Ambiente e método
(gcc, nasm disponível ou não, flags usadas, o que foi dinâmico e o que foi só estático)

## 3. Checklist de requisitos
Uma tabela por requisito (1, 2, 3 e R):
| Item | Descrição | Status | Evidência (arquivo:linha / teste) | O que falta ou está errado |
Status: ✅ Implementado | ⚠️ Parcial | ❌ Ausente | ❓ Não verificado

## 4. Pontos de decisão do enunciado
(jal/jr vs NASM x86-64; "mesmo id e tipo"; passagem de valores. Para cada um: o que o código faz hoje, as leituras possíveis, o que cada leitura implica.)

## 5. O que falta implementar
Para cada ⚠️/❌: o que falta, em qual arquivo/função entra e uma dica curta de como completar (sem escrever o código completo).

## 6. Bugs e falhas por prioridade
### 🔴 Crítico
### 🟠 Alto
### 🟡 Médio
### 🟢 Baixo
Cada bug: `ID` · `arquivo:linha` · descrição · como reproduzir (teste T## ) · consequência · requisito afetado · hipótese de origem (H##) se houver.

## 7. Resultado dos testes
Tabela T01-T20: Esperado | Obtido | Passou? (✅/❌/❓) e comando usado.

## 8. Hipóteses H1-H12
Para cada uma: Confirmada / Refutada / Parcial / Não verificada, com evidência. Cite também problemas que você achou e que **não estavam** na lista.

## 9. Ordem recomendada de correção
Lista numerada só com IDs, de 🔴 a 🟢, agrupando as correções que se resolvem juntas.
```

## Critérios de prioridade
- 🔴 **Crítico**: não compila/trava/crasha; quebra requisito obrigatório; erro não interrompe a compilação; assembly inválido em caminho comum (ex.: H1, H2, H3, H4).
- 🟠 **Alto**: comportamento errado em casos comuns; requisito só parcialmente cumprido; UB.
- 🟡 **Médio**: casos de borda, validação ausente, mensagem de erro fraca, estouro de limites.
- 🟢 **Baixo**: warnings, inconsistências menores, mensagens sem `\n`, debug incompleto.


## Cálculo e critérios adicionais
Há 32 subitens (17 + 7 + 7 + 1). Percentual entre itens verificados = 100 × (I + 0,5 × P)/(I+P+A). Cobertura = 100 × (I+P+A)/32. Se nada verificado, percentual indisponível. Informe também o limite inferior sobre todos os itens (denominador 32), sem equiparar não verificado a ausente no checklist. Para leituras ambíguas, apresente resultados separados se alterarem a pontuação. Classifique bugs pelo impacto real (corrupção de memória pode ser crítica mesmo em caso de borda); não conte o mesmo bug várias vezes. NASM montar não equivale a executar corretamente; diferencie análise estática, montagem, link e execução.
