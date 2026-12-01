# APPLY-LOG — 04-07 (Margem de mascaramento, AC-E1a; escuta do autor, AC-E1b)

Branch `paul/04-07`. Início: 2026-11-30. Skills obrigatórias: nenhuma se aplica (PLAN §skills).

## Task 1 — Oráculo da NMR + validação com o GstPEAQ: DONE · qualify PASS

**Leitura:** Kabal 2003, renderizado página a página (PyMuPDF num venv do scratchpad, fora do projeto): §2.1–2.9, §5.1, §5.5, §6.8.

**Implementação:** `reference/mascaramento_ref.py`, versão 04-07.1. Cobre janela, DFT, G_L, orelha, 109 bandas, ruído interno, espalhamento em frequência (potência 0,4) e no tempo, m_dB, NMR por banda, Total NMR_B, RelDistFrames_B a 1,5 dB, borda dos dados, e as variantes M e C.

**Correções durante o qualify:**
- **G_L:** a primeira leitura da eq. 5 pôs N_F dentro do radical, o que deu 33,1 dB a menos. O correto é √(3/8)·N_F. Conferência: G_L = 3,504 com A_max = 32768, igual a Kabal §2.4, e o seno de calibração dá 92,00 dB.
- **Teste da borda dos dados:** a tolerância estava errada. O primeiro grupo de 5 amostras que passa do limiar pode começar até 4 amostras antes do sinal (Kabal §5.1).

**Interpretações** (também registradas em FONTES):
- O centro da banda é a média das bordas; o texto da eq. 11 imprime a diferença.
- O ruído agrupado leva o piso E_min (eq. 16).

**Autoteste:** `autoteste ok`.
- 109 bandas contíguas, de 80 Hz a 18 kHz; U conserva energia.
- Calibração de 92 dB.
- Sinal idêntico: 0 quadros perturbados.
- Tom de 3 kHz em ruído branco, de −40 a 0 dB: a NMR máxima por quadro sobe de forma monotônica. Valores: M −13,22 / −3,25 / 7,09 / 17,34 / 27,51; C −12,29 / −2,29 / 7,71 / 17,71 / 27,71. O nível mais alto dá quadros perturbados.
- A borda dos dados exclui o silêncio inicial.
- As bordas de banda **não** foram comparadas com as tabelas da BS.1387, que não foi baixada; vale o acordo da fórmula relatado por Kabal.

**GstPEAQ** (HSU-ANT/gstpeaq `7397e49`, LGPL-2+):
- Compilado no scratchpad, sem sudo e sem autotools: `.deb` de dev do GStreamer 1.24.2 extraídos com `apt-get download` + `dpkg-deb -x`, `config.h` mínimo, gcc direto, link com `libgstfft`.
- CLI `peaq` com `console_output` ligado só na cópia local. Nenhum código entrou no repositório.

| Caso | GstPEAQ Total NMR_B (dB) | Oráculo M | GstPEAQ RelDistFrames_B | Oráculo M | Oráculo C (tot / RDF) |
|---|---|---|---|---|---|
| par1 puro × tinta | 25,067742 | 25,068 | 0,491103 | 0,4911 | 25,075 / 0,7331 |
| treino puro × tinta | 30,124792 | 30,125 | 0,786477 | 0,7865 | 30,127 / 0,8505 |
| par1 puro × puro | −130,982156 | −130,982 | 0,000000 | 0,0000 | −130,982 / 0 |

AC-2: diferença ≤ 0,001 dB e ≤ 0,0001, dentro da meta de 0,5 dB e 0,02. ODG do GstPEAQ, só informativo: par1 −3,318; treino −3,450; puro × puro 0,210.

**Achado antecipado (para a Task 2):** o par1 tem **49 % (M) e 73 % (C) de quadros perturbados**, com NMR total de +25 dB. O modelo aponta a tinta da Substituição padrão como muito acima do limiar de mascaramento. Isso será medido nos 4 pares, e o veredito será registrado pelo critério fixado.

FONTES: seção "Mascaramento (plano 04-07)". `reference/README.md`: linha do script.

## Task 2 — Medição do AC-E1a, `--autor` e página do autor: DONE · qualify PASS

**Estímulos e medição:**
- SHA-256 dos 10 WAV nivelados conferem com o manifest.
- `mascaramento_ref.py --pares out/escuta/nivelado --ganho-db -10 --ganho-db 10` → `reference/out/metricas_mascaramento.json`.

**Veredito: AC-E1a REPROVA.**
- **Controles:** negativo com 0 quadros perturbados; positivo com 221 (M) e 239 (C).
- **Pares**, quadros perturbados na pior variante (C): par1 206, par2 205, par3 215, par4 185, de 281.
- **Variante M:** 128–146 quadros.
- **Total NMR_B:** 23,7–25,6 dB.
- **NMR máxima por quadro:** até 61,8 dB.
- **Calibração:** veredito igual em ±10 dB.

**Localização:**
- ≥ 92 % das células perturbadas estão nas bandas 59–65 (fc 3042–3784 Hz), mais a banda 58, vizinha.
- Na banda da tinta, a diferença (teste − referência) fica a −2,1 dB da referência.
- A perturbação ocupa todas as fases do segundo do rolo (45–93 % por décimo).
- Leitura e direções para a ADR de recalibração em `04-07-MARGEM.md`. Não executadas: SCOPE LIMITS.

**Ferramentas e páginas:**
- `analisar.py --autor`: veredito de n = 1 com o crítico de 14/16; casos no `--autoteste`, que dá ok; teste de ponta a ponta com JSON sintético (9/16 → "sem detecção").
- README do kit: seção do AC-E1b.
- Página `out/escuta/abx_carlos.html` (semente 777) gerada; os hashes de o1..o5, da página de teste, do manifest e dos WAV ficaram inalterados (`sha256sum -c`).

## Checkpoint — Escuta do autor (2026-12-01): resolvido

**AC-E1b:** `abx_carlos.json` em `out/escuta/resultados/`.
- Semente 777; o sha256 dos estímulos é igual ao do manifest.
- 16/16 acertos, 4/4 em cada par, 2 trocas por tentativa, 2,8 min no total.
- Equipamento: VOLT 2 + DT 990 PRO de 250 Ω (abertos, desvio do protocolo §5).
- Sala e posição do volume não informadas.
- **Notas exploratórias não fornecidas** `[pendente]`.
- Um `abx_teste.json` ficou em Downloads, fora de `resultados/`, e foi ignorado.

## Task 3 — Registro e documentos do gate M2: DONE_WITH_CONCERNS · qualify PASS

`analisar.py --autor` → crítico 14/16, p ≈ 1,5·10⁻⁵, **detecção**.

**Cópias de evidência** na fase:
- `04-07-AC-E1b-relatorio.md`
- `04-07-abx_carlos.json`
- `04-07-manifest-escuta.json`

**Documentos atualizados:**
- **Emenda da ADR-020:** modelo, variantes, calibração, critério e resultados `[medido]`.
- **ACCEPTANCE:** o AC-E1a está sem `[pendente]`, com o critério fixado.
- **Protocolo:** §9b (AC-E1b).
- **MARGEM:** seção do AC-E1b e checklist do gate.

**Concerns:**
- **C1:** as notas exploratórias não vieram. Seguem pendentes: PINCEL, troca fria e pitch +12 st.
- **C2:** fones abertos, fora do protocolo §5. Com 16/16, isso não muda o veredito.

## Verificação do plano

| Verificação | Resultado |
|---|---|
| `mascaramento_ref.py --autoteste` | ok |
| `analisar.py --autoteste` | ok |
| `gen_golden.py --check` | 38 arquivos, 0 divergência |
| `ctest --test-dir build` | 116/116 |
| `src/`, `tests/`, `abx_modelo.html`, `preparar.py`, VOCABULARIO | sem diff contra `main` |
| Hashes dos WAV nivelados e das páginas o1..o5 | inalterados |

## Resumo do APPLY
| Task | Status | Qualify |
|---|---|---|
| 1 Oráculo + GstPEAQ | DONE | PASS |
| 2 Medição do AC-E1a | DONE | PASS |
| Checkpoint | escuta do autor | 16/16 |
| 3 Registro | DONE_WITH_CONCERNS (C1, C2) | PASS |

**Desvios:** nenhum de escopo.

**Resultados:**
- **AC-E1a:** REPROVA.
- **AC-E1b:** detecção.
- **Gate M2:** não aprovável como está. Próximo passo, pela ADR-020: ADR de recalibração. Decisão do Carlos no UNIFY.
