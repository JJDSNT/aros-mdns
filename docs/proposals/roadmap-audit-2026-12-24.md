# Auditoria dos roadmaps, 2026-12-24

**Referência para decisões futuras, não uma fila de implementação. Nada aqui está em vigor**: os roadmaps, o inventário de defeitos e o plano de PRs não foram alterados por ela. A versão auditada do roadmap AROSTCP é a do commit `2222252`; a apresentação mudou depois, sem mudar o conteúdo.
Objeto: [roadmap AROSTCP](../arostcp/roadmap.md), [roadmap mDNS](../mdns/roadmap.md), [defeitos](../arostcp/defects.md), [plano de PRs](../arostcp/pr-plan.md), [evidências](../arostcp/evidence/),
contra os patches, o upstream `8ccf1f6826` e o [material recuperado](../../recovered/README.md).
**[F]** é fato, verificado hoje no código, no git, no GitHub ou nos registros. **[R]** é recomendação minha.

## Conclusão

O roadmap de AROSTCP faz sentido no conteúdo; está atrasado na forma e **para no lugar errado: há 27 contribuições prontas e nenhum passo de entrega**.
O de mDNS não reflete o projeto: é um marcador de posição de 16/12, enquanto há 23 PRs aceitos e um plano M01 a M20 que vivia noutro repositório.
O que eu mudaria primeiro: entregar AT-M36 e AT-M13 ao upstream antes de abrir o estudo do pool.
Os objetivos do roadmap legado foram quase todos cumpridos antes de o atual começar (seção 6).

## 1. Incoerências encontradas [F]

| # | Onde | O que está escrito | O que é |
|---|---|---|---|
| 1 | roadmap mDNS | "aguardando recuperação" | recuperado; 23 PRs aceitos; `bonami.library` aposentada (#2264) |
| 2 | roadmap AROSTCP, abertura | "aguardando recuperação... marcador de posição" | a tabela logo abaixo é o roadmap real |
| 3 | roadmap AROSTCP, 2a | AT-M01 "corrigido no fork" | certo para os branches; as partes 1 e 2 **não estão na pilha integrada**, o que só a linha 3i diz |
| 4 | defeitos, AT-M16 | "corrigido" | só a metade `SIOCGLIFADDR` está na soma; a de `SIOCGIFCONF` vai com o AT-M13 |
| 5 | roadmap 3i, `current_state` anterior | conflito em `net/if.c` | a fusão de três vias resolve `if.c` sozinha; o único conflito é uma linha do `mmakefile.src` dos testes. **O 3i é menor do que parecia** (compilar e testar a soma continua necessário) |
| 6 | plano de PRs | cobre AT-M01 a M10, M13, M14, M16, M18, M20 e o guarda M25 | **sem PR previsto:** AT-M21 a M24, M27, M28, M29 com M31, M32 a M36, P01, T11 a T13. São as mais recentes, e entre elas está a regressão nossa |
| 7 | plano de PRs, em cada um | "compilado para m68k, não executado" | desde então a suíte rodou em m68k emulado (519 de 519) |
| 8 | roadmap, seção do W2 | AT-M07 "só começa com autorização" | feito e qualificado |
| 9 | todos | - | as **chaves TCP (#2462)** não aparecem em lugar nenhum |
| 10 | plano de consolidação | auditoria RFC é "o primeiro marco técnico" do mDNS | não começou; o roadmap a cita, sem data nem dono |

## 2. Dado como concluído, com qualificação incompleta [F]

| Item | O que falta |
|---|---|
| AT-M25 | um programa Rust real |
| AT-M13, M16, prefixo de alias | nunca rodaram **dentro** da pilha integrada, nem em m68k com ela |
| AT-M07 | só a contagem; esperar por memória é o AT-P02 |
| AT-M08 e M10 | só `tap.device`; nenhum outro driver SANA-II |
| Toda a pilha integrada | m68k só emulado; sem recargas sob carga em SMP; sem vetores de bytes (Q3); `AUTOSIZE` falha às vezes em SMP (AT-T03) |
| #2732 | só hosted x86_64; m68k não foi rodado |

No que li, não encontrei teste marcado como aprovado sem ter sido executado.

## 3. Trabalho concluído, mas fora dos roadmaps [F]

**#2462, chaves TCP:** sorteadas no primeiro uso, uma por finalidade, as dos SYN cookies renovadas. Fechado em 01/12 "para voltar, rebaseado, quando o #2449 entrar"; o #2449 entrou e ninguém voltou.
Hoje conflita com o upstream em quatro arquivos (`tcp_subr.c`, `tcp_syncache.c`, `tcp_compat.h`, `Readme.md`). O motivo continua: as chaves são sorteadas uma vez, na partida, antes de haver entropia, e nunca trocadas.
**[R]** Incorporar, prioridade média, depois das entregas de defeito. Precisa de rebase e de qualificação nova; não é só reenviar.

## 4. Os sete itens recuperados

Origem: lista de defeitos do aros-matter ([`bugs.md`](../../recovered/aros-matter/AI_context/bugs.md), [`followup.md`](../../recovered/aros-matter/AI_context/followup.md)).

| Item | Natureza | Situação hoje [F] | Sobreposição | Opinião [R] |
|---|---|---|---|---|
| **B101** | AROSTCP: a falta de memória não libera os fragmentos IPv6; a do IPv4 libera | **aberto**, no upstream e na nossa soma: `pr_drain` do IPv6 é nulo, `icmp6_drain()` vazio | ao lado do AT-M28, que corrigiu o limite e não isto; e do AT-P02 | **Incorporar**, média-baixa. Até 64 fragmentos presos quando o pool acaba. Pequeno e com modelo no KAME. Fazer junto com a preparação do AT-P02, que precisa disso para medir direito |
| **B99** | AROSTCP: `netstat -i` mostra 0 pacotes recebidos, erros e colisões em SANA-II | **quase todo aberto**: só os descartes (`if_iqdrops`) passaram a ser contados | **já contemplado: é o AT-S01**, que o descreve por inteiro | **Não criar item.** Anotar no AT-S01 a origem. Eu anteciparia só o AT-S01, pela mesma razão do AT-M30: sem contadores, medir o pool é às cegas |
| **B92** | AROSTCP: `INITIAL` absurdo no `general.config` impede a partida | **aberto**: só se exige maior que zero; os outros campos têm teto | nenhuma | **Não incorporar como marco.** Uma linha, exige erro do usuário. Levar de carona no primeiro PR que toque `mb_check_conf()`, provavelmente o do AT-P02 |
| **B83** | mDNS: o próprio pacote, ouvido noutra interface mais de 1 s depois, vira conflito falso e o nome muda | **aberto**, limite documentado no #2307; reproduzido com atraso artificial de 2 s | M08 (defesa do nome) reduz a consequência | **Incorporar ao M08**, baixa. Precisa de duas interfaces no mesmo segmento e atraso incomum |
| **B84** | mDNS: ao perder uma família de endereços, quem só ouve essa família não recebe a despedida | **aberto**, documentado no #2307; dura até 120 s | nenhuma; toca M07 | **Registrar como limite conhecido**, sem compromisso. Na perda de cabo não há como corrigir; só a remoção ordenada teria ganho |
| **B77** | mDNS em m68k: intervalos de 1 s saem com 965 a 994 ms | **aberto, causa desconhecida**; também com o mdnsd anterior. Só visto em emulação | é uma medida que a auditoria RFC fará | **Não incorporar.** Vira um caso da auditoria. Pode ser do emulador ou do `timer.device`, não do mdnsd |
| **CX1** | mDNS: interface gráfica (commodity) e catálogos | **superado.** Foi feita (NetServices) e **recusada pelo mantenedor "em qualquer forma"** (#2364) | a parte de tradução é o M14 | **Encerrar.** Só os catálogos das ferramentas seguem, no M14; o mantenedor disse que, se desejados, são um PR próprio |

Outros registros antigos que valem leitura quando a auditoria RFC começar, **não verificados no código atual**: MD07 (o número de um nome trocado por conflito se perde ao reiniciar) e MD08 (drivers que filtram multicast), de aros-midihub.
Os demais itens abertos daquela lista não são de rede ou são de outros projetos.

## 5. Superado, redundante ou sem lugar [F]

- Os planos "recuperar o roadmap" (C0 a C3) estão cumpridos; resta a auditoria RFC.
- M09 e M10 dependem do que o #2732 tiver quando for aceito; hoje são observações sobre ele.
- M07 já tem código de vários endereços: é qualificar, não implementar.
- O estado de um mesmo item aparece em até quatro lugares: tabela do roadmap, seções "state", defeitos e plano de PRs. Foi assim que o AT-M01 escapou.
- O upstream não mudou nada em rede desde a base das correções (`aae1127b75`): a pilha integrada funde sem conflito **hoje**. Isso não dura.

## 6. Correspondência com o roadmap legado

Está numa página própria, permanente: [o roadmap legado e o que foi feito dele](../arostcp/legacy-roadmap.md). É referência histórica e estratégica:
um objetivo legado não atendido não é uma pendência, e nenhum entra nas seções seguintes por ter estado lá.

Para esta auditoria importa uma conclusão: a diferença de escopo entre os dois roadmaps não é incoerência. O legado partia dos protocolos, o atual das necessidades de Matter e
libwebsockets, e o essencial do primeiro já estava aceito no upstream quando o segundo começou.

## 7. Avaliação técnica [R]

**A direção está certa.** Usar a linhagem BSD com a história das soluções mostrou valor no AT-M36, e a qualificação é mais rigorosa do que o usual.

**O que mudaria:**

1. **Entregar passa à frente de construir.** As correções prontas envelhecem, dependem umas das outras em cadeias de até quatro, e cada semana aumenta o custo de rebase. O risco maior do projeto hoje não é técnico, é o acúmulo.
2. **AT-M36 primeiro.** É regressão nossa, está no upstream, é independente e pequena. Depois AT-M13 (memória corrompida por um pedido comum), depois AT-M18 e AT-M28 (este, barato para um atacante).
3. **Antes do pool, uma etapa curta de instrumentos:** AT-M30, AT-S01 e B101. O próprio [brief](../arostcp/pool-architecture-brief.md) pede o AT-M30 antes.
4. **O estudo do AT-P02 com o AT-P03 continua sendo o próximo grande trabalho**, começando pelo controle de admissão (alternativas 1 e 2 do brief), a única que responde ao que o m68k mostra.
5. **AT-M15 subiria do grupo "baixo".** É leitura de memória já liberada por falta de trava; vista no código, não reproduzida. Primeiro, reproduzir. O AT-M17 também: troca de ordem que engana programas BSD.
6. **AT-E01 (endianness) antes dos PRs que tocam formatos na rede**, ou ao menos os vetores do Q3: a regra é obrigatória no AGENTS.md e nada foi feito. A suíte em m68k reduz o risco, não o elimina.
7. **mDNS: fazer a auditoria RFC, começando pelo M02.** No caminho de recepção (`mdnsd.c`, `mdns_packet.c`), IPv4 e IPv6, não há verificação de que o remetente está no enlace antes de o pacote ser tratado. Pode ser defeito de segurança; falta provar com teste.

**O que estamos negligenciando:** hardware real (nenhuma medida em Amiga, nem em driver além do `tap.device`); a ocupação do mantenedor, para quem 27 PRs de uma vez não são revisáveis; e a publicação binária dos pares de SDK, sem a qual repetir a qualificação noutra máquina exige recompilá-los.

## 8. Sequência que proponho [R]

Opinião, para quando a ordem for discutida. A que vale é a do roadmap.

| | AROSTCP | mDNS |
|---|---|---|
| 1 | integration-6: 3i, com a suíte; é a base de tudo o que segue | acompanhar o #2732 |
| 2 | PRs, com autorização: AT-M36; A (AT-M13); F (AT-M18); AT-M28. Poucos abertos por vez | auditoria RFC, M02 e M03 primeiro |
| 3 | AT-M30, AT-S01, B101 | ordem de M01 a M13 pelo resultado |
| 4 | estudo do AT-P02 com o AT-P03 | M14, com o #2732 aceito |
| 5 | #2462; AT-M15 e M17; as demais entregas em ondas, pela dependência | M08 com B83 |
| Contínuo | Q3 e AT-E01; hardware real quando houver | |

## 9. Questões em aberto, para quando o responsável quiser tratá-las

1. Entregar antes do estudo do pool, com o AT-M36 na frente?
2. O destino de cada um dos sete itens, como na seção 4?
3. O #2462 volta ao roadmap?
4. Corrigir as dez incoerências da seção 1, deixando o estado de cada item num lugar só ([contribuições](../arostcp/contributions.md)) e os roadmaps só com direção e ordem?
5. Para o mDNS, adotar o [rascunho de roadmap](mdns-roadmap-draft-2026-12-24.md)? Foi escrito antes desta auditoria e teria de ser ajustado ao que for decidido (hoje ele lista B77, B83 e B84 como limites).
