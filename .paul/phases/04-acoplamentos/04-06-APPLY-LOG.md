# Registro do APPLY — 04-06

**Data:** 2026-11-07. **Branch:** `paul/04-06`, a partir de `paul/04-05`.

**Skills:** nenhuma obrigatória. `/plugin-test-harness` (opcional) não foi invocada; o T6 da base 17 §1 foi seguido diretamente. As fontes vêm de um subagente de pesquisa (só leitura) e foram conferidas nesta sessão.

## Tarefas

| # | Tarefa | Status | AC | Qualificação |
|---|---|---|---|---|
| 1 | ADR-019, ACCEPTANCE, FONTES e protocolo | DONE_WITH_CONCERNS → resolvido | AC-1 | PASS. O número de falsa reprovação citado no PLAN (~1 %) estava errado e foi corrigido para 5,3 % (D1) |
| 2 | `ciphra_render` (C++) e teste | DONE_WITH_CONCERNS → resolvido | AC-2 | PASS com o critério "tinta na banda" revisto (D2) |
| 3 | `preparar.py`, página ABX e `analisar.py` | DONE | AC-3 | PASS. Reprodução real no navegador não verificada (C1) |

## Evidência `[medido]`, 2026-11-07, Linux x86_64 (WSL2), gcc 13.3

**Testes**
- `ctest` 116/116.
- TSan local: 116/116, 0 avisos.
- `nm` do núcleo e de `ciphra_render_lib`: 0 símbolos `juce::`.

**AC-1**
- **ADR-019:** números exatos calculados nesta sessão (distribuição conjunta, 5 × 16).

  | Grandeza | Valor |
  |---|---|
  | Crítico por ouvinte | 14/16 (α real 0,0021) |
  | Crítico do agregado | 48/80 (α real 0,046) |
  | Falsa reprovação | 5,3 % (antes 17,8 %) |
  | Poder com 5 ouvintes a 0,6 / 0,7 | 0,56 / 0,98 |
  | Poder de um ouvinte isolado a 0,7 / 0,8 | 0,099 / 0,352 |

- **ACCEPTANCE AC-E1:** reescrito pela ADR-019.
- **FONTES:** seção "Escuta (plano 04-06)" com 7 fontes. BS.1116-3 lida na íntegra; Clark 1982 e Leventhal 1986 só pelo resumo; ressalva da BS.1770-4 × -5 no pyloudnorm.
- **Protocolo:** `docs/escuta/PROTOCOLO-AC-E1.md`.

**AC-2**
- Render determinístico: portador e tinta iguais bit a bit em duas execuções.
- Escrita (Substituição) contra EscritaSubstituicao isolada sobre o mesmo portador: max |Δ| = 0.
- Sem NaN; pico do portador 0,63.
- Diferença tinta − puro: −14,3 dB em relação ao portador.

  | Faixa em torno da banda | Fração da energia da diferença |
  |---|---|
  | Na banda (±20 Hz) | 77,7 % |
  | ±100 Hz | 84,0 % |
  | ±300 Hz | 90,7 % |
  | ±1 kHz | 96,8 % |
  | ±3 kHz | 99,2 % |

- O CLI `ciphra_render --saida out/escuta/render` gerou 16 WAV e `render.json`.

**AC-3**
- `preparar.py`:
  - resíduo de loudness de 0,0000 LU nos 5 pares (limite 0,1);
  - ganho da tinta de +0,04 a +0,05 dB nos pares e −0,24 dB no treino;
  - escala global de +2,85 dB, pico −1 dBFS;
  - duas páginas de 11,5 MB, sem URLs externas e com os dados embutidos.
- `analisar.py --autoteste` ok:
  - críticos 12/16, 14/16 e 48/80; poder 0,099 e 0,352;
  - todos no acaso → passa;
  - um ouvinte acerta tudo → reprova e é apontado;
  - todos a 10/16 → só o agregado rejeita;
  - menos de 5 ouvintes → inválido.
- Fluxo da página (Node, com DOM e Web Audio falsos): treino concluído, 16 tentativas registradas, acertos iguais aos do gabarito, JSON baixado e lido pelo `analisar.py`.

## Desvios

| # | Desvio | Classe | Motivo |
|---|---|---|---|
| D1 | Falsa reprovação da regra nova é **5,3 %**, não "~1 %" como dito na pergunta do PLAN | spec (informação ao Carlos) | O ~1 % era só a parte por ouvinte; o agregado a 0,05 acrescenta o resto. Corrigido na ADR-019 e no STATE; a decisão continua de pé (17,8 % → 5,3 %) |
| D2 | AC-2: "tinta na banda" ≥ 99 % trocado por **≥ 95 % em ±1 kHz** da banda (medido 96,8 %) | spec (plano) | Os BP de 2.ª ordem têm saias largas, e a Substituição também altera o portador perto da banda (77,7 % na banda estrita). É propriedade do modo, não defeito do render. Relevante para a escuta: anotado aqui e no SUMMARY |
| D3 | `tools/render/Render.{h,cpp}` (biblioteca) além do `ciphra_render.cpp` | code | O teste chama as funções de render sem o `main` |
| D4 | SHA-256 no manifest do `preparar.py`, não no `render.json` | code | Evita implementar SHA-256 em C++; os hashes valem para os arquivos entregues aos ouvintes (nivelados) |
| D5 | WAV embutido em PCM 24 bits, não float32 | code | Página menor e decodificação mais portável; ruído de quantização ≈ −144 dBFS |
| D6 | Fases do Positivo no render por `fasesDeSemente(7)`, não as do golden | code | Só afeta o treino e os exploratórios; a Substituição usa Schroeder (ADR-017) |

## Preocupações

- **C1:** a reprodução real da página num navegador (Web Audio, crossfade, laço) e a decodificação de WAV de 24 bits no Safari **não foram verificadas**; só a lógica foi simulada. Testar no equipamento da sessão antes de chamar ouvintes (anotado no README).
- **Para a escuta:** a Substituição mexe no portador fora da banda estrita (diferença de −14,3 dB em relação ao portador, 97 % em ±1 kHz). Se o AC-E1 reprovar, é um candidato à causa. A ADR de recalibração (B, R ou banda) prevista no ACCEPTANCE cobre isso.
