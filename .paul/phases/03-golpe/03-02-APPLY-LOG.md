# Registro do APPLY — 03-02

**Data:** 2026-11-06. **Branch:** `paul/03-02` (a partir de `paul/03-01`). **Skills:** `/dsp-implementer`, `/aliasing-auditor` e `/rt-safety-reviewer` já carregadas nesta sessão (03-01) e aplicadas aqui. Este registro alimenta o UNIFY.

**Revisão do plano antes do APPLY:** o rascunho 03-02 (pool + variação + mitigação + RT da fase) foi dividido. A mitigação de aliasing virou este 03-02; o resto virou o 03-03 (`git mv`, commit `b4db33c`).

## Tarefas

| # | Tarefa | Status | AC | Qualificação |
|---|---|---|---|---|
| 1 | Amostra com níveis e construirNiveis | DONE | AC-2 | PASS depois de 1 redesenho (D1) |
| 2 | Escolha de nível na Voz e verificação de aliasing | DONE_WITH_CONCERNS | AC-1, AC-3 | PASS com critério de SAR refinado (D2); preocupação: perda de agudos em pitch-up |

## Evidência `[medido]`, 2026-11-06, Linux x86_64 (WSL2), gcc 13.3, RelWithDebInfo

- `ctest --test-dir build`: **71/71** (15 casos em `ciphra_tests_golpe`, 6 novos); `gen_golden.py --check` 32 arquivos, 0 divergências; `nm -C libciphra_core.a | grep -c juce::` = 0.
- **AC-1:** 162 casos (3 combinações de taxa × 6 tons × 9 cents), tabela completa em `aliasing/saida_cpp_03-02.txt`.
  - Dobra na banda: pior −105,8 dBFS (limite −60 dBFS).
  - SAR com f0 e fe ≤ 10 kHz: pior 46,5 dB (limite 40 dB).
  - "Antes × depois" registrado em `03-01-ALIASING.md` §7.
- **AC-2:**
  - Comprimentos e taxas dos níveis conferidos: {2n, 2n, n, ⌈n/2⌉} e {2fs_a, 2fs_a, fs_a, fs_a/2}, com n ∈ {1, 5292, 5760, AMOSTRA_MAX} × 2 fs.
  - Margens zeradas; recusa de entradas inválidas sem tocar na saída.
  - Passagem ≤ 0,0014 dB até 0,8·corte; rejeição ≤ −96,2 dB a partir de 1,2·corte e nas imagens do nível 0.
  - Testes do 03-01 verdes (golden e bit a bit pelo caminho bruto).
- **AC-3:**
  - 0 alocações em 10 000 blocos com 4 vozes e r de 0,25 a 4,35.
  - Independência de bloco com níveis (3 fs × 9 r × 5 tamanhos de bloco): max |Δ| = 0.
  - Custo da voz com níveis de 6,2 a 7,6 ns/amostra, contra 6,2 a 7,8 no caminho bruto (mesma máquina, 3 rodadas; variação da máquina maior que a diferença).
  - `construirNiveis` ≈ 0,4 µs por amostra original (≈ 53 ms para 2^17), fora do audio thread.

- **CI: não rodou.** Desde `b4db33c`, todo run termina em `startup_failure` sem nenhum job: runs 42182740314 e 42185005575 (push), 42185220440 (dispatch em `paul/03-02`) e 42185278538 (dispatch em `paul/03-01`, que antes passava em 42180333515).
  - O `ci.yml` não mudou, e o githubstatus mostra Actions "operational".
  - Hipótese `[pendente]`: limite de minutos ou de gasto das Actions na conta (repositório privado). Não verifiquei: a API de billing pede o escopo `user`.
  - Linux local: verde. macOS e TSan: sem evidência neste plano.

## Revisão RT da mudança (skill `rt-safety-reviewer`)

- **Seção A:**
  - `Voz::disparar` ganhou `nivelPara`: laço de até 4 iterações com `std::min` e multiplicações. Deixou de usar `log2`.
  - `process` só troca o acesso `a.x(i)` por um ponteiro `base_` do nível. Sem alocação, lock ou exceção; `noexcept` mantido.
- **Seção B:**
  - O índice da Hermite continua em [−1, comprimento do nível + 2], dentro da margem de 4 de cada nível.
  - `limite_` usa o comprimento do nível.
- **Seção C:**
  - `construirNiveis` escreve na Amostra e roda **só fora do audio thread**: custo O(n·taps), ≈ 53 ms no pior caso; documentado no header.
  - Pelo triplo buffer, o escritor só toca no slot de escrita.
- **Seção D:** os FIR rodam fora do RT; nada muda no estado do filtro da voz (RT-10 continua).
- **Achados:** nenhum novo. RT-11 (tempo de vida da Amostra) segue para o 03-03.
- **Caixas-pretas:** libm (`sin`, `sqrt` no projeto dos FIR, fora do RT).
- **Veredito parcial:** aprovado com S3 (RT-10 e RT-11 herdados).

## Desvios

| # | Desvio | Classe | Motivo |
|---|---|---|---|
| D1 | Desenho dos níveis mudou em relação ao plano. Níveis ≥ 1 têm taxa = 8 × o corte (memória 5,5× em vez de 3,75×). Escolha de nível pela dobra audível em vez de ⌈log₂ r⌉. Taps {65, 129, 255, 511} em vez de 255 | code (plano) | A 1.ª medição reprovou: níveis decimados a 4× o corte deixavam SAR de 29 dB perto do corte, e ⌈log₂ r⌉ cortava a banda com +30 cents |
| D2 | AC-1: SAR ≥ 40 dB exigido com f0 **e** fe ≤ 10 kHz (o plano dizia só fe) | spec (plano) | Tons de 15–19 kHz lidos em pitch-down ficam em 28–37 dB; baixar isso exigiria nível 0 a 4× (7,5× de memória). O limiar já era [recomendação] do 03-01 |
| D3 | AMOSTRA_MAX de 2^18 para 2^17 (2,73 s a 48 kHz) | code | 5,5× de memória: ≈ 2,9 MB por slot e ≈ 8,7 MB no triplo buffer |
| D4 | FFT de 16 384 pontos no teste do AC-1 (o plano dizia 32 768) | code | Com 2^17 a amostra não cobre 32 768 saídas com r = 4,35 |
| D5 | `aliasing/saida_cpp_03-02.txt` novo, fora de `files_modified` | code | Tabela completa do "depois" |

## Preocupações

- **DONE_WITH_CONCERNS (tarefa 2):** perda de agudos em pitch-up pela granularidade de oitava.
  - Exemplos: +12 st a 48 kHz dá −6 dB em 12 kHz; +30 cents com 48 → 44,1 kHz dá −6 dB em ≈ 12,2 kHz.
  - Não é aliasing, e o AC passa, mas é audível em teoria. Pendente de escuta na fase 04.
  - Opções se incomodar: níveis de meia oitava (mais memória) ou afrouxar o limite da dobra para fs − F com F < 20 kHz.
