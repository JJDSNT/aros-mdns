# Auditoria dos roadmaps, 2026-12-24

**Para decisão do responsável. Nada aqui está em vigor**: os roadmaps, o inventário de defeitos e o plano de PRs não foram alterados.
Objeto: [roadmap AROSTCP](../arostcp/roadmap.md), [roadmap mDNS](../mdns/roadmap.md), [defeitos](../arostcp/defects.md), [plano de PRs](../arostcp/pr-plan.md), [evidências](../arostcp/evidence/),
contra os patches, o upstream `8ccf1f6826` e o [material recuperado](../../recovered/README.md).
**[F]** é fato, verificado hoje no código, no git, no GitHub ou nos registros. **[R]** é recomendação minha.

## Conclusão

O roadmap de AROSTCP faz sentido no conteúdo; está atrasado na forma e **para no lugar errado: há 27 contribuições prontas e nenhum passo de entrega**.
O de mDNS não reflete o projeto: é um marcador de posição de 16/12, enquanto há 23 PRs aceitos e um plano M01 a M20 que vivia noutro repositório.
O que eu mudaria primeiro: entregar AT-M36 e AT-M13 ao upstream antes de abrir o estudo do pool.
Os objetivos do roadmap legado foram quase todos cumpridos antes de o atual começar; o que ficou para trás e faz falta são meios de prova, não funções (seção 6).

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

O legado é o do aros-matter, de outubro e novembro: [Backlog 2](../../recovered/aros-matter/AI_context/backlog2.md), os
[grupos de PRs](../../recovered/aros-matter/AI_context/research/2026-10-31-arostcp-pr-groups-plan.md) 1 a 12 ([mapa](../../recovered/aros-matter/AI_context/research/2026-11-09-roadmap.md)) e o
[Backlog 3](../../recovered/aros-matter/AI_context/backlog3.md), dos requisitos do Open Screen.

**Os dois respondem a perguntas diferentes** [F]. O legado partia dos protocolos: o que as RFCs pedem e o que FreeBSD e Linux têm. O atual partiu de programas
reais, Matter e libwebsockets: o que impede um port de funcionar sem contorno. Isso explica por que o atual começa por `iovec`, `getifaddrs()`, `ioctl()` e memória, e
não fala de congestionamento nem de RFCs do TCP. **Não é incoerência; é que o legado, no essencial, foi cumprido antes.**

### Atendidos [F]

| Objetivo legado | Como |
|---|---|
| Segurança do TCP: portas efêmeras, RFC 5961, keepalive e `TCP_USER_TIMEOUT`, API (B2-A, grupo 4) | #1998, #2078, #2023 |
| Path MTU IPv4 e IPv6, buraco negro, DF e MTU para UDP (B2-B, grupos 2 e 3) | #2005, #2006, #2011 |
| Recuperação com SACK, RACK, TLP, anulação por D-SACK (B2-B, B2-D, grupo 6) | #2085, #2099, #2208 |
| RTT e RTO em ms, relógio monotônico, HyStart++, CUBIC, vazão (B2-C, grupo 7) | #2153, #2155, #2167, #2194. **O #2155 trouxe o AT-M36** |
| ECN | #2011: aceita, não propõe, como Linux e FreeBSD |
| IPv6 em redes reais: DNS por anúncio, roteadores, zonas, estado do endereço (grupo 5) | #2031, #2050, #2053. O trabalho atual achou onze defeitos nessa área (AT-M22 a M24, M27 a M29, M31 a M35) |
| Paridade IPv4: conflito de endereço, alcançabilidade, `IP_PKTINFO` (grupo 11) | #2218 |
| Integração com o mDNS e `.local` (grupo 12) | #2264, #2304 |
| Interface surda e filas presas sob falta de memória (B3) | #2717, #2731 |

### Contemplados no roadmap atual, por outro caminho [F]

| Objetivo legado | Onde está hoje |
|---|---|
| Escolha de endereço e várias interfaces (B3-08) | AT-M01, M02, M05, M14, M21, M22, M27, com mais rigor do que o previsto |
| UDP e TCP sob carga, buffers (B3-07) | AT-P02 com AT-P03 |
| "Todo tamanho ligado ao que a máquina oferece", com auditoria dos valores fixos | **só em parte**: AT-P03 cobre buffers e pool; as tabelas e os caches não |
| Observabilidade (B2-D, B3-12) | AT-S00 a S06, AT-M30 |
| Custo no m68k | caracterização feita em emulação; medir por pacote falta, está no brief |
| Chaves e entropia do TCP | **#2462**, que nenhum dos dois roadmaps ativos lista (seção 3) |

### Descobertos

| Objetivo legado | Situação [F] | Opinião [R] |
|---|---|---|
| **Fuzzing** de segmentos e fragmentos (B2-D) | nunca feito; nenhum item o prevê | **O que eu resgataria.** AT-M28, M29, M31, M32 e M35 são todos erros de remontagem ou de leitura de opções, achados um a um, por leitura e sorte. É o que um fuzzer acha em lote |
| **Bancadas de rede do legado**: perda, reordenação, roteador com MTU menor, relógio (`tests/tcp`, `ipv4`, `ipv6`) | recuperadas; `run-suite.sh` roda só a suíte CUnit | **Resgatar as que cobrem o que já entregamos.** O CUnit quase não exercita perda real. Barato: existem |
| Opções gerais do socket alteradas sem `splnet` (grupo 6) | aberto no código: `SO_REUSEADDR`, `SO_REUSEPORT` e outras | Juntar ao **AT-M15**; mesma família, baixa |
| Opções nos SYN cookies | aberto: a validação do cookie devolve só o MSS | Baixa. Só perde quem conecta durante uma inundação. Se feito, com o #2462, que mexe no mesmo código |
| PRR ligado por padrão | existe, desligado; a medição de novembro deu empate | Encerrar: decidido com dado |
| F-RTO, pacing | ausentes | Só com ganho medido, como o legado já dizia. RACK, TLP e D-SACK cobrem o principal |
| TCP Fast Open | ausente | Abandonar |
| PLPMTUD para TCP (RFC 8899) | ausente; há detecção de buraco negro | Baixa; o que existe resolve o caso comum |
| Multicast por fonte, IGMPv3 | ausente; **cancelado pelo responsável em 12/11** | Manter fora |
| Gateway IPv4 morto | ausente | Só com caso real |
| Funções Roadshow que são só esboço | declaradas, registram "not implemented" | Só se um programa pedir |
| SNTP | não encontrei na árvore de rede | Serviço do sistema, não da pilha: fora deste projeto |
| QUIC sobre AROS (B3-09) | a pilha dá o que o legado listou como requisito (DF, MTU, ECN em UDP); não encontrei teste de QUIC | Pertence ao consumidor. Mas é um bom **próximo port de prova**: exercita UDP como a libwebsockets exercitou TCP |

**Avaliação [R].** O roadmap atual não abandona o legado; continua-o pelo lado que ele não via, o dos programas, e foi esse lado que achou a maior parte dos defeitos. O que se perdeu
no caminho não são funções de protocolo, são **meios de prova**: fuzzing e bancadas com perda. É isso que eu traria de volta. O risco de guiar-se só por ports é o inverso: não aparece o que
nenhum port usa. O AT-M36 é o exemplo: uma suíte inteira passava e uma conexão desistia em 26 s.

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

**O que estamos negligenciando:** fuzzing e bancadas com perda, do legado (seção 6); hardware real (nenhuma medida em Amiga, nem em driver além do `tap.device`); a ocupação do mantenedor, para quem 27 PRs de uma vez não são revisáveis; e a publicação binária dos pares de SDK, sem a qual repetir a qualificação noutra máquina exige recompilá-los.

## 8. Sequência que proponho [R]

| | AROSTCP | mDNS |
|---|---|---|
| 1 | integration-6: 3i, com a suíte; é a base de tudo o que segue | acompanhar o #2732 |
| 2 | PRs, com autorização: AT-M36; A (AT-M13); F (AT-M18); AT-M28. Poucos abertos por vez | auditoria RFC, M02 e M03 primeiro |
| 3 | AT-M30, AT-S01, B101 | ordem de M01 a M13 pelo resultado |
| 4 | estudo do AT-P02 com o AT-P03 | M14, com o #2732 aceito |
| 5 | fuzzing de remontagem e opções; bancadas do legado na qualificação; #2462; AT-M15 e M17; as demais entregas em ondas, pela dependência | M08 com B83 |
| Contínuo | Q3 e AT-E01; hardware real quando houver | |

## 9. Decisões que peço

1. Entregar antes do estudo do pool, com o AT-M36 na frente?
2. O destino de cada um dos sete itens, como na seção 4?
3. O #2462 volta ao roadmap? E, do legado, o fuzzing e as bancadas com perda?
4. Corrigir as dez incoerências da seção 1, deixando o estado de cada item num lugar só ([contribuições](../arostcp/contributions.md)) e os roadmaps só com direção e ordem?
5. Para o mDNS, adotar o [rascunho de roadmap](mdns-roadmap-draft-2026-12-24.md)? Foi escrito antes desta auditoria e teria de ser ajustado ao que for decidido (hoje ele lista B77, B83 e B84 como limites).
