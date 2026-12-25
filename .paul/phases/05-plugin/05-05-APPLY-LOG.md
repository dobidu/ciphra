# APPLY-LOG — 05-05 (Margem e ρ em C++, medidor ao vivo)

Data: 2026-12-25. Branch `paul/05-05`. PLAN aprovado pelo Carlos ("sim") na mesma sessão.
Skills: `dsp-implementer` (Task 1), `plugin-test-harness` (testes), `rt-safety-reviewer` (Task 3).

## Task 1 — analise:: no núcleo e golden → DONE, qualify PASS
- `src/core/analise/`: `Fft.h` (radix-2 promovida de `tests/espectro_teste.h`, que agora a usa), `Legibilidade`, `Margem`.
- Golden novos: `analise_margem_par.json` e `analise_rho_janela.json`. Só eles foram escritos (script de junção em scratch). O MANIFEST foi juntado **preservando as notas** e ganhou a `nota_05_05`; `queda_caos_seed*` não foram tocados.
- **AC-1** `[medido]`:
  - NMR máxima por quadro: |Δ| = 9e-14 dB (M) e 1,3e-13 dB (C);
  - por banda (quadro 140): 3,2e-7 dB (M) e 2,8e-12 dB (C);
  - Total NMR_B: Δ 7e-15 dB;
  - RelDistFrames_B: Δ 0;
  - números do medidor iguais;
  - autoteste do oráculo repetido em C++: bandas, calibração 92,0002 dB SPL, idêntico sem perturbação, tom monotônico, borda dos dados.
- **AC-2** `[medido]`:
  - imagem inteira (32 s): ρ₁ Δ −3,2e-8, ρ₂ Δ −2,7e-8 contra o AC-T4;
  - janela de 8 s: Δ ~1e-16 contra `analise_ref`, com as contagens por coluna exatas.
- `ctest` 152/152; `gen_golden.py --check` 43 arquivos, 0 divergências. Commit `4d0cea9`.

## Task 2 — Medidor, segunda ImageTable da FUNDIÇÃO, derivação no plugin → DONE, qualify PASS
- `src/medidor/Medidor` (sem JUCE):
  - FIFO SPSC de pedaços de 256 amostras (1024 pedaços, ≈ 5,5 s a 48 kHz) e anel de 8 s;
  - cálculo da janela mais nova a cada 0,5 s com o Medidor ligado, publicação por seqlock;
  - lacuna no fluxo reinicia a janela.
- FUNDIÇÃO: `iniciar(…, imagensMedidor = nullptr, periodo)` publica a mesma ImageTable nos dois buffers.
- Plugin: médias do portador (antes da TINTA) e da saída da TINTA; posição da imagem; `empurrar`; `ligarMedidor` com contagem; o editor liga e desliga.
- Custo da janela `[medido]`: 163 ms → 116 ms (`FftTabelada`, produto complexo à mão) → **67 ms** (dois quadros reais por FFT). Meta < 100 ms.
- `ctest` 158/158. Commit `1009229`.
- Achado no qualify: o teste exigia ≥ 8 cálculos em 4 s de áudio. A thread drena vários passos de uma vez e calcula só a janela mais nova (por projeto), então a expectativa do teste estava errada. Corrigido o teste.

## Task 3 — AC-L3 de ponta a ponta, TSan, documentos, revisão RT → DONE, qualify PASS
- `tests/test_plugin_medidor.cpp`, 3 casos:
  - **AC-3**: 20 s com portador Sidechain = portador de referência; ρ₁, ρ₂, Margem p5 e fração **idênticos** ao offline da mesma janela (tolerância do AC: ±0,02 / ±1 dB / ±0,02); 0 alocações;
  - desligado não calcula; o editor liga e desliga, com contagem;
  - FIFO cheia descarta e conta, e a saída fica bit a bit igual à sem Medidor.
- TSan `[medido]`: núcleo + Medidor 135/135, plugin 20 + 2 pulados, CIPHRA-Q 4/4; 0 avisos.
- Build: 0 avisos em `src/`, `tests/` e `tools/` com todos os fontes nossos recompilados (filtro do 05-04).
- `ctest` **161/161**; `gen_golden.py --check` 0 divergências.
- Documentos: SPEC §4.7 (medidor) e §5 (3 linhas na tabela); README-Plugin; README-Analise (equação → linha, tolerâncias, custo).
- Revisão RT: `05-05-RT-REPORT.md`, **aprovado com S3**: RT-27 e RT-28 abertos, RT-29 corrigido (alignas).
- Dois achados no qualify, ambos de teste:
  1. **Segfault na saída** quando o caso do editor roda sozinho: a lista estática de `DeletedAtShutdown` nascia depois do `ScopedJuceInitialiser_GUI` estático do teste. Corrigido em `tests/plugin_teste.h` (âncora antes).
  2. **TSan reprovou o AC-3**: o último cálculo só sai com 0,5 s novos, então a janela final pode terminar antes do total. Os testes agora usam o `fimJanela` publicado e exigem que menos de 0,5 s fique sem cálculo.

## Desvios do PLAN (para o UNIFY)
| # | Desvio | Motivo |
|---|---|---|
| D1 | Arquivo novo `reference/analise_ref.py` (fora de `files_modified`) | A regra do gen_golden põe a matemática nos `*_ref.py`, e `tinta_ref.py` é limite (oráculo do AC-T4) |
| D2 | ρ₂ com hop N2/4, não N2/8 como dizia o texto da Task/AC-2 | O AC-T4 (0,3691) usa hop_frac = 4 (`test_tinta_substituicao.cpp`); seguir o AC |
| D3 | Saída para o Medidor tirada **antes** do ganho de saída (o PLAN dizia "depois da guarda") | A Margem compara com o portador sem ganho: com `saida.ganho` ≠ 0 dB o ganho viraria "ruído". Se a guarda dispara, o Medidor recebe silêncio |
| D4 | Desligamento no destrutor do editor, não em `editorBeingDeleted` | Não é virtual no JUCE 9.0.5 (`juce_AudioProcessor.h:1333`, conferido 2026-12-25) |
| D5 | Medidor desligado não copia nada no audio thread (o PLAN: "só drena") | Custo zero com o editor fechado; a thread ainda descarta o que sobrou |
| D6 | Coluna por ⌊p + 1e-9⌋ | Posição somada por bloco pode ficar 1 ulp abaixo de borda exata; para o relógio do oráculo não muda nada (distância mínima c/fs) |
| D7 | Arquivos fora de `files_modified`: `Escrita.h` (`amostras()`), `Ponte.h/.cpp` (`chaveN1`, `loop`), `tests/plugin_teste.h` (âncora), `CIPHRAProcessor.h` (`medidorParaTeste`) | Mínimos para posição da imagem, CHAVE/loop no Medidor e o teste |
| D8 | FIFO de pedaços fixos de 256 amostras, não de "blocos de até maxBlock" | `FifoSpsc` exige T trivialmente copiável de tamanho fixo |

## Preocupações e pendências (não bloqueiam)
- Margem só a 48 kHz (Kabal §2.1). Noutra fs fica inválida `[pendente: reamostrar]`, e ρ usa N arredondado à potência de 2 `[recomendação]`.
- O N1 do Medidor é o pedido na Ponte, não o da tabela publicada. Durante a troca de CHAVE, a medida pode misturar os dois por até uma janela (observação para a UI do 05-06).
- Custo medido em WSL2; o AC-P1 e a máquina de referência ficam para a fase 06.
- CI parado (bloqueio do STATE): evidência só local.
