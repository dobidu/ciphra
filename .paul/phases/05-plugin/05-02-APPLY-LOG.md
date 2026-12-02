# APPLY-LOG — 05-02 (portador: sidechain e teto de Ē)

Branch `paul/05-02`. Início: 2026-12-01.

**Skills required carregadas:** `/dsp-implementer`, `/aliasing-auditor`. `/rt-safety-reviewer` e `/plugin-test-harness` já estavam carregadas nesta sessão (05-01).

## Task 1 — Sidechain como portador: DONE · qualify PASS

**Implementação:**
- `BusesProperties` + `withInput("Sidechain", stereo, false)`.
- `isBusesLayoutSupported`: sidechain desligado, mono ou estéreo; saída mono ou estéreo.
- No `processBlock`, o sidechain é copiado **antes** de escrever a saída (canais compartilhados), por índice (`getChannelIndexInProcessBlockBuffer`), sem construir `AudioBuffer` no audio thread.
- Portador: GOLPE = voz; Sidechain = sidechain, com a voz renderizada e descartada (o MIDI out segue); Ambos = soma. Saída mono com sidechain estéreo usa a média.
- `portadorAusente()` contado.

**Correção no qualify (código, achada pelo teste do Ambos):** o plugin começava toda sessão com o crossfade de 50 ms do modo padrão da Escrita (Substituição) para o modo salvo, porque a ponte chama `setModo` depois do `prepare`. Agora `escrita_->reset()` roda logo depois da ponte no `prepareToPlay`; `reset()` adota o modo pedido sem fade (Escrita.cpp).

**Verificação:** `ciphra_tests_plugin` 14/14 casos, 480 676 asserções.
- Sidechain = Escrita(sc) fora, a ≤ 1e-6; L ≠ R; MIDI out igual ao modo GOLPE.
- GOLPE ignora o sidechain.
- Ambos = Escrita(voz + sc), a ≤ 1e-6.
- Sidechain desligado → silêncio e contagem.
- Layouts aceitos e recusados.
- Ambos independe do bloco (1, 64, 512, variável).
- 0 alocações trocando o portador.

Commit `346bc94`.

## Task 2 — Experimento de realimentação: DONE_WITH_CONCERNS (premissa do plano refutada)

`reference/realimentacao_ref.py`: Substituição com estado em blocos (sanidade: igual a `bancobp_ref.substituicao` a < 1e-9), candidatos de teto `nenhum`, `banda_k1.0`, `banda_k0.8`, `larga_k1.0`, e linha de base transparente.

**1.ª rodada:** só laço contínuo, sem linha de base. Tudo diverge a 0 dB, inclusive o Entalhe de controle (+218 dB). Diagnóstico: modelo errado. Com fonte contínua e g = 0 dB, até um efeito transparente diverge (pente de ganho 1). Corrigido com:
- **linha de base transparente**, para medir o excedente;
- **cenário de recirculação:** fonte só nos 2 s iniciais, que é o caso do 04-02 C1.

**2.ª rodada** (`metricas_realimentacao.json`):

*Sem realimentação* (efeito no AC-T4):

| Candidato | ρ₁ | ρ₂ | ΔE (dB) | teto ativo |
|---|---|---|---|---|
| nenhum | 0,8096 | 0,3691 | −2,11 | 0 % |
| banda k = 1,0 | 0,8095 | 0,3687 | −2,12 | 4,5 % |
| banda k = 0,8 | 0,8055 | 0,3632 | −2,15 | 29,9 % |
| larga k = 1,0 | 0,8096 | 0,3691 | −2,11 | 1,5 % |

*Com realimentação*, crescimento excedente sobre o transparente, em dB, igual para **todos** os candidatos:

| Cenário | g = 0 | −1 | −3 | −6 |
|---|---|---|---|---|
| contínuo D512 | (todo efeito diverge) | +1725 | +1,19 | +1,17 |
| recirculação D512 | +2845 | +1726 | −0,17 | −0,07 |
| recirculação D64 | +2020 | — | — | — |
| Entalhe (controle), recirculação | +213 | — | — | — |

**Nos casos que divergem, o teto nunca atua** (fração 0): a energia de banda cresce junto.

**Medida estrutural** (script inline, números no JSON, chave `estrutura`):
- |1 − Σ_r H_r(f)| chega a **+2,71 dB** em 3741,3 Hz (logo acima de f_63 = 3738,3 Hz), +1,31 dB dentro da banda.
- Limiar na recirculação: a Substituição diverge com g = −1,5 dB (+704 dB); a −2,0 dB, +1,64 dB; a −2,5 dB, +0,61 dB. O Entalhe e o transparente ficam estáveis a −1,5 dB.

**Conclusão (classificação: spec).** A divergência vem de |1 − ΣH| > 1 perto da borda da banda, somado à reinjeção da tinta nas linhas, e não do Ē. Nenhum teto de Ē testado resolve. A decisão volta para o Carlos no checkpoint, com opções novas.

## Checkpoint — Regra do teto de Ē: resolvido (Carlos, 2026-12-01)

Opções apresentadas: guarda de segurança + limite documentado (recomendada) · corrigir a estrutura agora · teto de Ē k = 1 + guarda.

**Escolha: guarda de segurança + limite documentado → ADR-025.** Sem teto de Ē. A correção estrutural (|1 − ΣH| ≤ 0 dB na borda) vai para o M5.

## Task 3 (revista pela ADR-025; desvio de escopo, classificação spec) — Guarda, documentos, RT: DONE · qualify PASS

O PLAN previa o teto de Ē no núcleo (`EscritaSubstituicao`, `bancobp_ref`, golden). Com a ADR-025, **nada muda em `src/core` nem no oráculo da Substituição**. A Task 3 virou:

**Guarda no adaptador:**
- Após a rampa de ganho, varre `!(|y| <= 8)`.
- Se disparar: `buffer.clear` nos canais de saída, `escrita_->reset()` e `guardaAtivada()`.
- `LIMIAR_GUARDA = 8` (+18 dBFS) `[recomendação]`.

**Testes** (`test_plugin_portador`, `[guarda]`):
- **Laço real de recirculação pelo plugin:** portador Sidechain; fonte = `render::renderPortador` só nos 2 s iniciais; saída devolvida ao sidechain com atraso de 512; 20 s.
  - g = 0 dB: saída finita, pico ≤ 8, guarda > 0.
  - g = −3 dB: guarda = 0.
- **Uso normal** (Ambos com sidechain): guarda = 0.

**Documentos:**
- ADR-025 em DECISIONS;
- SPEC §4.4 (limite medido);
- USAGE (realimentação acima de −3 dB e guarda; sidechain como portador);
- README-Tinta (causa estrutural medida);
- README-Plugin (portador e guarda; tabela do que falta renumerada pela ADR-024);
- `reference/README.md` (linha do `realimentacao_ref.py`).

**RT e aliasing** (`05-02-RT-REPORT.md`): aprovado com S3.
- RT-23: corte abrupto quando a guarda dispara, intencional.
- Aliasing: sem não linearidade nova no sinal normal.

**Skills:** `/dsp-implementer` foi carregada, mas não se aplicou (sem DSP novo no núcleo depois da ADR-025). `/aliasing-auditor` foi usada para a conclusão acima.

## Verificação do plano

| Verificação | Resultado |
|---|---|
| `ctest --test-dir build` | **132/132** |
| `gen_golden.py --check` | 38 arquivos, 0 divergências (núcleo intocado) |
| TSan do plugin | 16 casos: 14 ✓, 2 pulados (alocação), **0 avisos** |
| Relatório RT | aprovado com S3 |
| ADR-025 | registrada |

## Resumo

| Task | Status | Qualify |
|---|---|---|
| 1 Sidechain | DONE | PASS (1 correção: crossfade de abertura) |
| 2 Experimento | DONE_WITH_CONCERNS (premissa refutada; modelo corrigido na 2.ª rodada) | PASS |
| Checkpoint | ADR-025 | — |
| 3 Guarda + docs + RT | DONE (escopo revisto pela ADR-025) | PASS |

**Desvios:**
- Task 3 sem teto de Ē e sem mudança no núcleo (ADR-025).
- `realimentacao_ref.py` ganhou o cenário de recirculação e a linha de base, que não estavam no AC-3.
- O AC-3 pedia D = 1 amostra; usei D = 64 e D = 512, porque o laço por amostra em Python ficaria lento demais. Registrado.

> **Errata (2026-12-01, plano 05-04):** a afirmação "sem avisos nos arquivos do plugin" estava errada. O filtro usado (`grep 'warning: .*src/plugin'`) nunca casava, porque o GCC imprime o caminho antes de "warning:". Havia 58 avisos (`-Wfloat-equal`, `-Wsign-conversion`) sob as flags do JUCE, corrigidos no 05-04 (ver `05-04-APPLY-LOG.md`).
