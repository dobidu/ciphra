# CIPHRA — Parâmetros (IDs estáveis)

**Escopo.** Lista normativa dos parâmetros automatizáveis e do estado não automatizável. IDs são strings estáveis (base 16 §4): renomear exige migrador de estado e ADR. **Data.** 2026-11-04.

Legenda de suavização: `SB` = smoothing por sub-bloco nos offsets de evento (base 16 §3); `G` = aplicado no próximo gatilho de rolo (não muda rolo em curso); `F` = dispara reconstrução na FUNDIÇÃO (debounce 50 ms), usa o anterior até chegar; `—` = discreto.

## QUEDA
| ID | Nome | Faixa | Padrão | Unidade | Suav. | Notas |
|---|---|---|---|---|---|---|
| `queda.modo` | Superfície | Plana, Caos | Plana | — | F | |
| `queda.duracao` | Duração L | 1/16 … 4 compassos (sync) ou 20–4000 ms | 1 compasso | PPQ/ms | G | `queda.sync` escolhe. No APVTS (05-01) o ID guarda a posição u ∈ [0, 1]: sync = 7 passos (1/16, 1/8, 1/4, 1/2, 1, 2, 4 compassos); livre = 20·200^u ms |
| `queda.sync` | Sincronizar | on/off | on | — | G | |
| `queda.restituicao` | Restituição e | 0,05–0,98 | 0,80 | — | F | Plana: só G (forma fechada) |
| `queda.peso` | Peso | 0,25–4 | 1 | × | SB | ex-Gravidade (ADR-004) |
| `queda.deriva` | Deriva | 0–1 | 0,35 | adim. | F | só Caos |
| `queda.mesa_amp` | Relevo da mesa | 0–0,5 | 0,15 | adim. | F | só Caos |
| `queda.mesa_beta` | Mesa → restituição | 0–1 | 0,2 | — | F | só Caos |
| `queda.quant` | Quantização q | 0–1 | 0 | — | G | 0,7 = "quase-swing" |
| `queda.grade` | Grade | 1/8, 1/16, 1/32, 1/64, tercinas | 1/32 | — | G | tercinas = 1/8T, 1/16T, 1/32T (05-01) |
| `queda.curva` | Curva de velocity γ | 0,25–4 | 1 | — | G | |
| `queda.faixa_db` | Faixa dinâmica D | 12–60 | 36 | dB | G | |
| `queda.inverter` | Inverter | on/off | off | — | G | |
| `queda.gatilho` | Gatilho | Nota, Transporte | Nota | — | — | |
| `queda.padrao` | Posições (Transporte) | máscara de 16 passos | passo 1 | — | G | |
| `queda.dt_min` | Piso de intervalo | 1–20 | 3 | ms | G | |
| `queda.semente` | Semente | 0–65535 | 1 | — | F | determinismo |
| `queda.zonas` | Zonas | 1–8 | 4 | — | F | Caos: x → zona |

## GOLPE (voz)
| ID | Nome | Faixa | Padrão | Unidade | Suav. |
|---|---|---|---|---|---|
| `golpe.ligado` | Voz interna | on/off | on | — | — |
| `golpe.afinacao` | Afinação | −24–24 | 0 | st | G |
| `golpe.var_cents` | Variação de altura | 0–100 | 30 | cents | G |
| `golpe.var_inicio_ms` | Variação de início | 0–10 | 2 | ms | G |
| `golpe.lp_base` | Corte base | 200–20000 | 12000 | Hz | SB |
| `golpe.lp_vel` | Corte × energia | 0–1 | 0,5 | — | SB |
| `golpe.ganho` | Ganho | −60–+6 | 0 | dB | SB |

## TINTA
| ID | Nome | Faixa | Padrão | Unidade | Suav. | Notas |
|---|---|---|---|---|---|---|
| `tinta.modo` | Escrita | Desligada, Positivo, Entalhe, Substituição | Substituição | — | — | troca com fade de 50 ms (crossfade de ganho igual; `tinta::Escrita`, plano 04-03) |
| `tinta.chave_n1` | CHAVE N1 | 8192, 16384, 32768 | 16384 | amostras @ fs_ref | F | valida δ pela §4.2 |
| `tinta.m` | Espaçamento m | 3–16 | 4 | bins | F | δ = m·48000/N1; UI mostra δ e a janela viável |
| `tinta.f_lo` | Linha mais grave | 500–12000 | 3000 | Hz | F | arredondada para bin da CHAVE |
| `tinta.linhas` | Fileiras R | 16–128 | 64 | — | F | imagem reamostrada |
| `tinta.colunas_por_s` | Colunas/s c | 0,25–δ/2 | 2 | col/s | F | limite superior imposto |
| `tinta.brilho` | Mapeamento | Linear, Log (60 dB), Gama 2,2 | Linear | — | F | |
| `tinta.veu` | VÉU (SMR) | −36–+6 | −12 | dB | SB | só Positivo; causal (ADR-018) |
| `tinta.pincel` | PINCEL p | 0–1 | 0 | — | SB | 0 = envelope lento (0,1 Hz), 1 = segue o rolo (δ/4); só Positivo (ADR-018) |
| `tinta.banda_bp` | Banda B | 1–δ/2 | 4 | Hz | F | Entalhe/Substituição |
| `tinta.inicio` | Início | compasso 1–999 | 1 | compasso | — | âncora da coluna 0 no compasso do host (ADR-026); sem host ou parado, relógio interno desde o prepare; antes dele, sem tinta |
| `tinta.loop` | Repetir imagem | on/off | off | — | — | desligado: depois da última coluna, sem tinta (fade de 50 ms, ADR-026) |
| `tinta.semente_fase` | Semente de fase | 0–65535 | 7 | — | F | fases do Positivo (ADR-014); a Substituição usa fases de Schroeder (ADR-017) |
| `tinta.portador` | Portador | GOLPE, Sidechain, Ambos | GOLPE | — | — | Sidechain é ouvido (a voz fica muda; o MIDI out segue); Ambos = soma (ADR-024) |

## Saída
| ID | Nome | Faixa | Padrão | Unidade | Suav. |
|---|---|---|---|---|---|
| `saida.ganho` | Ganho de saída | −60–+6 | 0 | dB | SB |
| `saida.midi` | MIDI out | on/off | on | — | — |
| `saida.bypass` | Bypass | on/off | off | — | — (marcado como bypass no formato) |

## Estado não automatizável
- Imagem (PNG embutido, reamostrada para R×C na FUNDIÇÃO; C ≤ 1024).
- Amostra do GOLPE (FLAC embutido, ≤ 10 s) ou uma por zona (≤ 8).
- Versão de esquema (inteiro no início do blob).
- **Formato (ADR-023, 2026-12-01):** imagem e amostra vão como float32 comprimido (gzip), não PNG/FLAC, para recarregar bit-exato (AC-F2); amostra limitada a AMOSTRA_MAX = 2^17 amostras (03-02). Formato completo em `src/plugin/Estado.h`.
