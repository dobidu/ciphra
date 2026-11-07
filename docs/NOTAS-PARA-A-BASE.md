# Propostas para a base de conhecimento (a aplicar pelo Carlos no Projeto Claude)

## Para `99-lacunas-e-pendencias.md` §C (contradições)
1. **Documento EQUATION × resolução STFT.** Afirma linhas a ~5 Hz resolvidas com N = 8192. Com Hann (lóbulo de 4 bins, `10` §8) a 48 kHz, resolver δ exige δ ≥ ~2,5·fs/N = 14,6 Hz; 5 Hz exige N ≥ 24000. Correção: N1 = 16384 com δ = 11,72 Hz, ou N1 = 32768 para δ ≈ 5,9 Hz. Evidência: `reference/viabilidade.py`.
2. **Documento EQUATION × "dissolve no comum".** Tinta isolada mantém ρ₂ = 0,78 com N = 1024 (borra verticalmente, não some). Quem esconde é o portador. Evidência: `reference/out/metricas.json`.
3. **Documento EQUATION × PGHI no banco de osciladores.** PGHI reconstrói fase a partir de |STFT| (F1); banco de osciladores não precisa de reconstrução de fase.
4. **Documento BUCEPHALUS × "deslocamento de formantes ±30 cents".** Reamostragem desloca altura e formantes juntos; formante independente exige envelope espectral.
5. **Documento BUCEPHALUS × Gravidade.** Com L fixo, g não altera instantes (análise dimensional).
6. **Paginação de "Phase Vocoder Done Right"** (F3): 1006–1010 vs 976–980 em fontes secundárias.

## Para `22-mapa-de-oportunidades.md` (nova linha)
| # | Ideia | V | N | C | P | F | Total |
|---|---|---|---|---|---|---|---|
| O14 | CIPHRA: rolos por física que escrevem imagem oculta por resolução | 2 | 3 | 2 | 2 | 2 | 11 |
Justificativa das notas: V = 2 (núcleo RT é engenharia conhecida; GRAVURA e escuta são pesquisa); N = 3 (sem produto equivalente conhecido — **[pendente]** busca de mercado); C = 2 (estimativa ~100 Mflop/s por instância, SPEC §4.6, a medir); P = 2 (QUEDA vira módulo de rolo do BAQUE); F = 2 (PGHI e inversão por otimização publicados; mascaramento ainda heurístico).

## Para `15` §3 / BAQUE
QUEDA (molde + agendador) é independente de TINTA e pode ser extraído como módulo de rolos do BAQUE (mesma licença GPLv3, se ADR-001 for aceita).

## Achados da fase 04 (2026-11-07) para a base
1. **Filtros não causais nos oráculos.** `gravura_ref`, `varredura_ref` e `tinta_ref` usam `sosfiltfilt` e média móvel centrada no Ē da Substituição e no VÉU. Isso não é realizável no audio thread. A versão causal custa pouco: ρ₁ −0,002 e ρ₂ −0,010 na Substituição; o VÉU com p = 1 fica a ≤ 0,04 da SPEC §4.5. Sugestão para `13` ou `20`: todo oráculo de DSP em tempo real deve ter também a variante causal (planos 04-02, 04-03).
2. **Offset DC contra denormais não serve em passa-banda.** O BP tem zero em DC e em Nyquist, e o estado decai mesmo com o offset de −200 dB da base `13` §5. Funciona zerar os estados com |x| < 1e-30 no fim do bloco. Também vale julgar o AC de denormais pela contagem de subnormais, não pelo tempo de bloco, que é ruidoso em VM (plano 04-01).
3. **Debounce puro sofre inanição sob automação contínua.** Uma thread de trabalho com debounce de 50 ms nunca construía nada com pedidos a cada ~3 ms. Faz falta uma espera máxima. Para a base `20` §C2/C5: pedidos de estado vão em FIFO com coalescer, não com descarte do mais novo (plano 04-05).
4. **Estatística de testes de escuta com vários ouvintes.** "Nenhum ouvinte com p < 0,05" com 5 ouvintes × 16 tentativas reprova em ~17,8 % dos casos mesmo com H₀ verdadeira. Bonferroni por ouvinte mais um teste agregado dá 5,3 % (ADR-019). Para a base `17` §1 (T6): registrar o critério com a correção e o poder (plano 04-06).
5. **ITU-R BS.1116-3 não é ABX.** O método dela é triplo estímulo com referência oculta e escala de nota; ela serve de fonte para ouvintes, treino, sessão, nível e ambiente. O ABX vem de Clark 1982 (plano 04-06).
6. **Crossfade entre saídas correlacionadas.** Na troca de modo, as duas saídas compartilham o portador: o crossfade de potência igual dá +2,9 dB no meio, e o de ganho igual não dá (plano 04-03).
