# reference/ — oráculos Python do CIPHRA

Implementações de referência em double (NumPy/SciPy) que (a) validaram a viabilidade do conceito antes de qualquer C++ e (b) geram os golden files (fase 00, `gen_golden.py`). **Não editar sem plano PAUL**; mudança de matemática aqui é mudança de SPEC.

| Script | O que faz | Saída |
|---|---|---|
| `viabilidade.py` | janela de δ para (fs, N1, N2) — SPEC §4.2 | tabela no terminal |
| `queda_ref.py` | molde Plano (forma fechada), molde Caos (eventos, custo fixo), agendamento, velocity — SPEC §3 | `out/queda_ref.json`; golden `queda_*`, incluindo `queda_caos_x0.json` (x0 do PCG64 e perfil da MESA para o C++, plano 04-04) |
| `tinta_ref.py` | modo Positivo, portador de rolos, métricas ρ₁/ρ₂, teste com MP3/AAC (ffmpeg) — SPEC §4.4–4.5 | `out/metricas.json`, `out/tinta_demo.wav`, `out/chave_vs_comum.png` |
| `golpe_ref.py` | voz do GOLPE: amostra de teste, Hermite de 4 pontos, 1 polo TPT, fade de 1 ms — SPEC §3.6 (plano 03-01) | golden `tests/golden/golpe_*` via `gen_golden.py` |
| `bancobp_ref.py` | banco BP com a H(z) do SVF TPT (bilinear pré-distorcida em f_r), modos Entalhe e Substituição (Ē causal) — SPEC §4.4 (planos 04-01, 04-02) | golden `tests/golden/tinta_portador_*`, `tinta_entalhe_*`, `tinta_substituicao_*` via `gen_golden.py` |
| `veu_ref.py` | oráculo causal do VÉU e do PINCEL no Positivo (detector butter(4, banda), LP δ/4 e 0,1 Hz, RMS_tinta analítico) — ADR-018 (plano 04-03) | golden `tinta_veu_*` via `gen_golden.py`; `out/metricas_veu.json` |
| `substituicao_ref.py` | métricas da Substituição: AC-T4 (Ē filtfilt × causal; fases de Schroeder pela ADR-017 desde o 04-03), AC-T6 (MP3/AAC 128k), ρ₂ com fases de Schroeder sob portador (plano 04-02) | `out/metricas_substituicao.json` |
| `gravura_ref.py` | modos Entalhe e Substituição com banco de BP — SPEC §4.4 | `out/metricas_gravura.json`, `out/entalhe_*` |
| `varredura_ref.py` | efeito da taxa de colunas no modo Substituição | `out/metricas_varredura.json`, `out/substituicao_*` |
| `mascaramento_ref.py` | Margem de mascaramento: NMR do modelo FFT do PEAQ básico (Kabal 2003 §2, §5.1, §5.5), variantes M (magnitude, eq. 115) e C (diferença complexa); `--autoteste`; validado contra o GstPEAQ — AC-E1a (plano 04-07) | `out/metricas_mascaramento.json` |
| `realimentacao_ref.py` | Substituição sob realimentação externa (contínua e recirculação), com linha de base transparente e candidatos de teto de Ē; base da ADR-025 (o teto não resolve; causa estrutural +2,71 dB) — plano 05-02 | `out/metricas_realimentacao.json` |
| `relogio_ref.py` | Tempo da tinta: envelope pela posição (fora/loop) e ganho de tinta com rampa de 50 ms, sobre a Substituição causal — ADR-026, plano 05-03 | golden `tinta_relogio_*` via `gen_golden.py` |

Requisitos: Python ≥ 3.10, numpy, scipy, matplotlib, ffmpeg (libmp3lame, aac). Tempo: `tinta_ref.py` ~1 min; `gravura_ref.py` e `varredura_ref.py` alguns minutos num núcleo.

Como ver a imagem nos WAVs: abra `out/substituicao_demo.wav` num analisador com janela Hann de **16384** pontos e zoom em 2900–3850 Hz; depois troque para 1024. Ajuste o contraste (piso do dB) — a imagem é fraca de propósito.

Imagem de teste: `tinta_ref.rosto()` é procedural (anel, olhos, sorriso), não é foto de ninguém (ADR-013).
