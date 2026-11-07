# Revisão RT, fechamento da fase 04 (skill `rt-safety-reviewer`)

**Data:** 2026-11-07. **Base:** `docs/base/20-checklist-real-time-safety.md`. **Comparado com:** `phases/03-golpe/03-03-RT-REPORT.md` e as revisões parciais dos planos 04-01 a 04-04 (APPLY-LOGs).

**Veredito: aprovado com S3.** Nenhum S1 ou S2.
- RT-09 foi **fechado** no 04-03 (reancoragem preguiçosa).
- RT-17 é novo e é S3: contrato de `Fundicao::pedir*`/`bombear`.
- QUEDA (Agendador, Plano), GOLPE e `comum/` não mudaram desde a fase 03 (`git diff d80aa3a..HEAD -- src/core/queda/Agendador* src/core/queda/Plano* src/core/golpe src/core/comum` vazio), e os relatórios anteriores valem.
- `queda::moldeCaos` é novo, mas roda na FUNDIÇÃO, fora do audio thread.

**Evidência de CI:** o GitHub Actions está em `startup_failure` desde `b4db33c` (bloqueio em STATE). Evidência local, 2026-11-07:
- Linux gcc 13.3: 115/115.
- TSan com clang 18 (`build-tsan`): 115/115 e 0 "WARNING: ThreadSanitizer". Inclui o stress de 2 s com audio × UI × FUNDIÇÃO.
- macOS: sem evidência.

## Escopo e pontos de entrada

| Ponto de entrada | Estado na fase 04 |
|---|---|
| `CIPHRAProcessor::processBlock` | Inalterado desde a fase 00; ainda não chama os núcleos (fase 05) |
| `queda::Agendador::process` | Inalterado; agora também recebe moldes Caos (04-04: blocos idênticos, 0 alocações) |
| `golpe::PoolVozes::process` | Inalterado desde o 03-03 |
| `tinta::Escrita::process` | Novo (04-03): ponto único da TINTA |
| `tinta::EscritaPositivo::process` (com VÉU), `EscritaEntalhe::process`, `EscritaSubstituicao::process` | Novos ou alterados (04-01 a 04-03) |
| `fundicao::Fundicao::pedirMolde/pedirImagem/bombear` | Novo (04-05): o único ponto da FUNDIÇÃO tocado pelo audio thread |

## Grafo de chamadas novo

| Função | Fonte | Observação |
|---|---|---|
| `Escrita::process` → `memcpy`, `std::cos` (só durante o crossfade) | `Escrita.cpp` | Buffers de `prepare`; a lambda `preencher` captura por referência, sem `std::function` |
| `EscritaPositivo::process` → `TriploBuffer::atualizar/leitura`, `aplicarTabela`, `EnvelopeColunas::pontos`, `BancoOsc::gerar/renormalizar/reancorar`, `DetectorBanda::amostra` | `EscritaPositivo.cpp` | `aplicarTabela` só na troca de tabela; reancoragem preguiçosa (RT-09) |
| `EscritaPositivo::observar` → `DetectorBanda::amostra` | `EscritaPositivo.cpp` | VÉU aquecido fora do Positivo |
| `aplicarTabela` → `DetectorBanda::configurar` (8 raízes complexas: `std::exp`, `std::sqrt`, `std::pow`, `tan`) | `DetectorBanda.cpp` | Só quando a banda muda (troca de CHAVE) |
| `Escrita::renderBP` → `aplicarTabelaBP` (`BancoBP::configurar`: R × `tan`; `PassaBaixaTPT::configurar`: 1 `tan`; `fasesSchroeder`: R × `fmod`; `BancoOsc::configurar`: R × sin/cos), `BancoBP::amostraPorLinha`, `PassaBaixaTPT::amostra`, `sqrt`, `limparEstadosPequenos` | `Escrita.cpp`, `BancoBP.h`, `PassaBaixaTPT.h` | Configuração só na troca de linhas, B ou δ (RT-15) |
| `EnvelopeColunas::pontos` → `envelopeExato` (`floor`, `cos` por linha a cada 32 amostras) | `EnvelopeColunas.h`, `Colunas.h` | Taxa de controle (SPEC §4.6) |
| `Fundicao::pedir*` → `FifoSpsc::enviar`; `bombear` → `FifoSpsc::bombear` | `Fundicao.h`, `FifoSpsc.h` | Política Coalescer: atômicos acquire/release, sem laço de espera |

## Seção A (proibições): limpa

- **Alocação:** nenhuma no caminho do audio. `[medido]`:
  - Escrita: 0 alocações em 3 fs × 1/2 canais, com troca de modo a cada 23 blocos, troca de tabela, io nulo, canal nulo e n = 0 (04-03 AC-5).
  - Entalhe e Substituição isolados: 0 alocações (04-01, 04-02).
  - Agendador com molde Caos: 0 alocações (04-04).
  - `pedir*` + `bombear` + leituras de triplo buffer: 0 alocações (04-05 AC-2).
- **Lock, espera, I/O, exceção:** nenhum. Tudo é `noexcept`, com `static_assert` em `test_tinta_rt.cpp`. O mutex da FUNDIÇÃO só é disputado por UI/estado e pela thread de trabalho (nenhuma é RT).
- **Custo limitado:** `[medido]` pior caso da Escrita, troca Entalhe ↔ Substituição contínua com R = 128 e 2 canais: 492 ns/amostra (2,4 % de um núcleo a 48 kHz). `pedir` + `bombear`: ≤ 0,25 µs.

## Seção B (contratos)

- **n, nulos, in-place:** `n` com clamp; io nulo e canal nulo tratados em todos os modos; a Escrita copia a entrada antes de misturar. Testes AC-RT2 de cada plano.
- **Independência de bloco:** `[medido]`:
  - Escrita igual bit a bit aos modos isolados em blocos {1, 64, 512, variável};
  - Entalhe, Substituição e VÉU com max |Δ| ≤ 3,7e-9 entre blocos;
  - Agendador com Caos idêntico em {1, 7, 64, 512, variável}.
- **Exceções documentadas:**
  - A troca de modo começa na amostra 0 do bloco seguinte ao `setModo`.
  - A troca de tabela vale no início do bloco (SPEC §5).

## Seção C (comunicação)

- **ImageTable:** a Escrita tem um consumidor só do triplo buffer, o `EscritaPositivo`, sempre chamado primeiro. O núcleo BP detecta a troca de slot pelo endereço de `leitura()`.
- **Molde, ImageTable e Amostra:** a FUNDIÇÃO é o único escritor de cada triplo buffer. `[medido]` stress de 2 s com o audio lendo a cada 0,5 ms, a UI carregando imagens e amostras e a FUNDIÇÃO publicando: 0 leituras incoerentes e 0 avisos do TSan.
- **Pedidos:** FIFO SPSC com coalescer. O audio é o único produtor; um pedido com a fila cheia fica pendente e o mais novo substitui o anterior (contado). `bombear()` empurra o pendente. Contrato vira **RT-17**.
- **Parâmetros:** setters não atômicos chamados no audio thread no início do bloco (RT-07, RT-14, RT-16).

## Seção D (numérico)

- **Subnormais:**
  - BancoBP, LP de Ē, DetectorBanda e LPs do VÉU têm proteção por limiar de 1e-30 por bloco.
  - `[medido]` 0 estados subnormais em 60 s de silêncio com FTZ desligado (AC-RT4, 04-01/02/03).
  - O 1 polo do GOLPE continua com RT-10 (FTZ no adaptador).
- **Fasores:** em double, renormalizados por bloco (02-01); reancoragem por tempo absoluto.
- **Não é RT, mas é estabilidade:** realimentação externa da Substituição diverge (04-02 C1). O teto de Ē está decidido pelo Carlos e fica para a fase 05.
- Sem `memset` grande, `map` ou `unordered_map`.

## Achados

```
RT-09 [S3] src/core/tinta/EscritaPositivo.cpp — reancoragem a cada bloco com io nulo — FECHADO (04-03)
  A Escrita tornava isto o caminho normal (Positivo inativo); agora a reancoragem é preguiçosa.

RT-14 [S3] EscritaEntalhe/EscritaSubstituicao setColunasPorS()/setBanda() — contrato de thread (04-01/02)
RT-15 [S3] troca de linhas/fases/B/δ zera BP e LP e reancora fasores; reprojeta o DetectorBanda — fade de
  50 ms na troca de CHAVE no adaptador (fase 05), como RT-08.
RT-16 [S3] src/core/tinta/Escrita.h setModo/setColunasPorS/setBanda/setVeu/setPincel — contrato de thread (04-03)

RT-17 [S3] src/fundicao/Fundicao.h pedirMolde()/pedirImagem()/bombear() — contrato de produtor único
  As FIFOs são SPSC: só uma thread (o audio thread) pode pedir. A UI não chama pedir*; usa carregar*.
  bombear() precisa ser chamado uma vez por bloco, senão o último pedido pode ficar pendente na FIFO cheia.
  Regra: 20 §C2. Correção: o adaptador (fase 05) chama bombear() no início de processBlock e pedir* só lá.
```

Herdados sem mudança: RT-02, RT-05, RT-06 (QUEDA); RT-07, RT-08 (TINTA); RT-10, RT-13 (GOLPE).

## Contagem

| Severidade | QUEDA | TINTA | GOLPE | FUNDIÇÃO (lado audio) | Total |
|---|---|---|---|---|---|
| S1 | 0 | 0 | 0 | 0 | 0 |
| S2 | 0 | 0 | 0 | 0 | 0 |
| S3 abertos | 3 (RT-02, 05, 06) | 5 (RT-07, 08, 14, 15, 16) | 2 (RT-10, 13) | 1 (RT-17) | 11 |

Fechados na fase 04: RT-09.

## Caixas-pretas não auditadas

- **libm:** `tan`, `sin`, `cos`, `exp`, `pow`, `sqrt`, `floor`, `fmod`.
- **`std::complex<double>`:** usado no `DetectorBanda::configurar`, só na troca de banda.
- **Só fora do audio thread:** `std::thread`, `std::mutex`, `std::this_thread::sleep_for` e `std::vector` (FUNDIÇÃO), e `construirNiveis`, `moldeCaos`, `reamostrarImagem`.

## Checklist do gate M2 (ROADMAP)

| Item | Estado |
|---|---|
| AC-T4 (Substituição padrão) | ✓ no C++ (04-03, Schroeder): ρ₁ 0,8096, ρ₂ 0,3691, ΔE −1,92 dB |
| AC-E1 (escuta ABX, ≥ 5 ouvintes) | **Pendente.** Protocolo, renders e análise no 04-06; a escuta é humana |
| ACs da fase 04: Q5, Q6, T4, T6 (informativo), RT4 | ✓ (local) |
| Revisão RT da fase sem S1/S2 | ✓ (este relatório) |
| Evidência em Linux e macOS | Só Linux local: CI parado desde `b4db33c` |

## Testes recomendados

- **Feitos:** guarda de alocação em todos os modos e no lado audio da FUNDIÇÃO; TSan local com stress de concorrência; independência de bloco; contagem de subnormais com FTZ off; `noexcept`.
- **Pendentes:**
  - TSan e macOS no CI quando o GitHub Actions voltar;
  - RADSan (fase 06);
  - FTZ e `bombear` por bloco no adaptador (fase 05);
  - benchmark p99,9 (AC-P1, fase 06).
