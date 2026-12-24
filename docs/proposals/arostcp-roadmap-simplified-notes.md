# Notas da proposta de simplificação do roadmap AROSTCP

Acompanha a [proposta](arostcp-roadmap-simplified-2026-12-24.md). Nada vigente foi alterado. Esta página existe só para a avaliação; aprovada a proposta, sai junto com ela.

## Para onde vai cada seção do roadmap vigente

"Inteira" quer dizer transferida palavra por palavra. **Nenhum documento novo é criado**: os destinos já existem. A versão vigente continua acessível no git, em `2222252`.

| Seção vigente | Na proposta | Detalhe |
|---|---|---|
| Abertura | reescrita | - |
| Status and order | "At a glance", "The sequence" e as tabelas "Missing" | as decisões e condições de cada item (3a a 3h): inteiras em `contributions.md`; as medidas do AT-T03 e a relação entre P01, P02 e P03: em `pool-study.md`; resultados das somas 2 e 3: já nas evidências ligadas |
| Matter-derived gaps: decisão de 17/12 e tabela AT-M01 a M05 | a decisão, em "The sequence" e "Rules" | escopo, aceite e proveniência: inteiros em `address-inventory.md`; AT-M04 em `defects.md` |
| AT-M06: state | em "Done" | inteira em `at-m06-design.md` |
| Two questions of design | AT-M21 e M25 em "Done" | inteira em `address-inventory.md` |
| Integrated qualification: plan | tabela completa, Q1 a Q5 | - |
| AT-M14, M03, M18, M20: state | uma linha | inteira em `address-inventory.md` |
| AT-M05 and AT-M02: state | uma linha | inteira em `at-m02-design.md` |
| AT-M01: state | uma linha | inteira em `address-inventory.md` |
| Findings from the WebSockets port | AT-P01 em "Done" | AT-M06 em `at-m06-design.md`; AT-P01 em `pool-study.md` |
| Send path (W2), abertura e tabela | tema 2 | `pool-study.md` |
| AT-M07 | a metade aberta do aceite, no AT-P02 | inteira em `defects.md` |
| AT-P02, AT-P03, AT-P04 | aceite palavra por palavra | mecanismo e medidas inteiros em `pool-study.md` |
| For all four | "Binding on the study" e "Rules" | inteira em `pool-study.md` |
| Architecture and reference hierarchy | "Rules", condensada | inteira em `address-inventory.md` |
| AT-M04 historical diagnosis and design | - | inteira em `defects.md` |
| Execution priority and gates | "The sequence" e "Rules" | inteira em `address-inventory.md` |
| SANA-II interface observability | tema 4 | já em `sana2-observability.md` |

## Fatos vencidos que a proposta não repete

São correções de fato, não de prioridade:

1. "Aguardando recuperação dos roadmaps; marcador de posição": já não é.
2. "Q2 a Q5 não rodaram": o Q2 rodou em emulação, como a própria tabela diz.
3. AT-M07 "só começa com autorização separada" e AT-M06 "registro apenas": foram autorizados e feitos.
4. No 3i, "conflitos em `net/if.c`": a simulação de hoje só deu conflito no `mmakefile.src` dos testes. A proposta omite a frase; o passo é o mesmo.

## Critérios desta versão

- As quatro frentes são só agrupamentos temáticos para leitura: não são marcos, não mudam a sequência e não têm objetivos próprios.
- Só há material do roadmap vigente e das páginas que ele já usa. Não há PRs antigos classificados, nem nada da auditoria ou do roadmap legado.
- Onde o vigente não registra critério de aceite, há um traço. Nenhum foi criado.
- Agrupamentos que poderiam ser outros: AT-M07 e M09 em memória; AT-M08, M10 e M11 em SANA-II. Mudar o grupo não muda o item.
- O AT-M30 está no passo 6 do roadmap e como "a fazer primeiro" no brief do pool. A proposta mantém o passo 6.

## Se for aprovada

Trocar o `roadmap.md`, transferir as seções acima, ajustar os links que apontavam para elas (na proposta, só o do AT-P04) e conferir que nada se perdeu. O estado repetido em `defects.md` e `pr-plan.md` seria um passo seguinte, à parte.
