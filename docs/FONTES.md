# CIPHRA — Fontes

**Data de verificação.** 2026-11-04. Classificação: `aberta`, `paga`, `institucional` (CAPES/IEEE/AES). "Lido" indica o que foi efetivamente lido nesta rodada; o resto é apontador.

## Externas
- **F1.** Z. Průša, P. Balazs, P. L. Søndergaard, "A Noniterative Method for Reconstruction of Phase From STFT Magnitude", *IEEE/ACM TASLP* 25(5):1154–1164, maio 2017, DOI 10.1109/TASLP.2017.2678166; preprint arXiv:1609.00291. Acesso: `aberta` (arXiv) / `institucional` (IEEE). Lido: resumo e introdução (método baseado na relação entre derivadas parciais da fase e do log-magnitude para janela gaussiana; funciona também com Hann; não iterativo; boa inicialização para métodos iterativos). Código: LTFAT/PHASERET (licença **[pendente]**).
- **F2.** Z. Průša, P. L. Søndergaard, "Real-time spectrogram inversion using phase gradient heap integration", *Proc. DAFx 2016*, Brno. Acesso: `aberta` (anais DAFx). Não lido; referência vista na lista bibliográfica de F3/F4. Páginas **[pendente]**.
- **F3.** Z. Průša, N. Holighaus, "Phase Vocoder Done Right", *Proc. EUSIPCO 2017*, Kos. Acesso: `aberta` (Zenodo, CC BY 4.0; arXiv:2202.07382). Lido: resumo (correção de fase por estimação e integração do gradiente de fase, usando RTPGHI). **Contradição de paginação**: a página do grupo de Brno lista pp. 1006–1010; uma lista de referências de Holighaus, Průša e Koliander traz a mesma obra duas vezes, com pp. 1006–1010 e 976–980. Usar 1006–1010 até conferir no IEEE Xplore.
- **F4.** Z. Průša, P. Rajmic, "Toward High-Quality Real-Time Signal Reconstruction From STFT Magnitude", *IEEE Signal Processing Letters* 24(6):892–896, 2017, DOI 10.1109/LSP.2017.2696970. Acesso: `aberta` segundo a página dos autores / `institucional`. Lido: resumo (combina RTPGHI e GSRTISI-LA). Uso: alternativa se algum dia houver síntese por iSTFT.
- **F5.** R. Decorsière, P. L. Søndergaard, E. N. MacDonald, T. Dau, "Inversion of Auditory Spectrograms, Traditional Spectrograms, and Other Envelope Representations", *IEEE/ACM TASLP* 23(1):46–56, 2015, DOI 10.1109/TASLP.2014.2367821. Acesso: `institucional`. Lido: resumo (otimização no domínio do tempo que minimiza a distância a uma representação de envelope alvo; aplicado a espectrogramas STFT). Seções **[pendente]**.
- **F6.** Y. Qiu, LBFGS++ (header-only, L-BFGS e L-BFGS-B, depende de Eigen), licença MIT — README do repositório `yixuan/LBFGSpp` e cabeçalho de `LBFGS.h` (copyright 2016–2026). Acesso: `aberta`. Verificado em 2026-11-04.
- **F7.** JUCE, referência de `juce::AudioPlayHead::PositionInfo` (docs.juce.com, ramo develop/master): a classe descreve o tempo no início do callback atual; getters retornam `Optional`; `getTimeInSamples`, `getPpqPosition`, `getBpm`, `getPpqPositionOfLastBarStart`, `getLoopPoints`, `getIsPlaying`. Acesso: `aberta`. Verificado em 2026-11-04 (a página não indica versão 9.0.5 explicitamente — **[pendente]** confirmar no header da 9.0.5).
- **F8.** free-audio, `clap-juce-extensions`, README: suporte CLAP não oficial para JUCE (6, 7 e 8 no título do README), licença MIT, não suporta hospedagem CLAP. Acesso: `aberta`. Verificado em 2026-11-04 via espelhos do README; JUCE 9 **[pendente]**.
- **F9.** Wikipedia, verbete "Windowlicker" (seção do B-side): espectrograma logarítmico do B-side ("Equation"/"Formula") mostra retrato perto do fim. Acesso: `aberta`. Fonte terciária, usada só para contexto cultural. **F9b.** Red Bull, "evolution of aphex twin visual style": faixa composta com MetaSynth. `aberta`, secundária.
- **F10.** Wikipedia, verbete "Come to Daddy (song)": "Bucephalus Bouncing Ball" é B-side do EP de 6 out. 1997. `aberta`, terciária.
- **F11.** C. Kahler, PAUL — Plan-Apply-Unify Loop, README (estrutura `.paul/`, formato de PLAN.md, estados DONE/DONE_WITH_CONCERNS/NEEDS_CONTEXT/BLOCKED, SPECIAL-FLOWS). Licença MIT. `aberta`. Lido em 2026-11-04 (espelho do README do GitHub).

- **F12.** JUCE 9.0.5, tag `9.0.5` no repositório `juce-framework/JUCE`, commit `d60b7a78030661574a615b586d9325ba7a7fa7dd` (`git ls-remote`). Lidos no código-fonte baixado pelo CPM: `extras/Build/CMake/JUCEUtils.cmake` (`_juce_initialise_target`: PRODUCT_NAME, COMPANY_NAME, PLUGIN_MANUFACTURER_CODE, PLUGIN_CODE, IS_SYNTH, NEEDS_MIDI_INPUT, NEEDS_MIDI_OUTPUT, IS_MIDI_EFFECT, FORMATS; `JucePlugin_IsMidiEffect` derivado de IS_MIDI_EFFECT), `extras/Build/CMake/JUCEHelperTargets.cmake` (`juce_recommended_warning_flags`), `modules/juce_audio_processors_headless/processors/juce_AudioProcessor.h` (virtuais puras de `AudioProcessor`; na 9.0.5 a classe mora no módulo novo `juce_audio_processors_headless`), `modules/juce_audio_basics/buffers/juce_FloatVectorOperations.h` (`ScopedNoDenormals`). `aberta`. Verificado em 2026-11-05.
  - **Adaptador (planos 05-01 a 05-03), verificado em 2026-12-01** no mesmo fonte: `juce_audio_processors_headless/utilities/juce_AudioParameter{Float,Int,Bool,Choice}.h` (construtores com Attributes), `juce_AudioProcessorParameterWithID.h` (`ParameterID(id, versionHint)`), `juce_core/maths/juce_NormalisableRange.h` (`setSkewForCentre`), `juce_audio_processors/utilities/juce_AudioProcessorValueTreeState.h` (`getRawParameterValue`, `copyState`, `replaceState`), `juce_audio_basics/audio_play_head/juce_AudioPlayHead.h` (`PositionInfo`: campos `Optional`; `getIsPlaying`/`getIsLooping` = bool), `juce_audio_basics/midi/juce_MidiBuffer.h` (`data` público; a capacidade do `juce::Array` não é exposta), wrappers `juce_audio_plugin_client_{VST3.cpp:3844, AU_1.mm:276, AUv3.mm:563, AAX.cpp:1938}` (`ensureSize(2048)`; o `AudioProcessorPlayer` do Standalone não reserva), `juce_core/zip/juce_GZIP{Compressor,Decompressor}*Stream.h`, `juce_data_structures/values/juce_ValueTree.h` (`writeToStream`, `readFromData`), `juce_AudioProcessor.h` (`copyXmlToBinary`, `getXmlFromBinary`, `BusesProperties::withInput`, `getChannelIndexInProcessBlockBuffer`), `juce_GenericAudioProcessorEditor.cpp` (parâmetros numa `TreeView`; usado nas capturas do README) e `extras/Build/CMake/JUCEUtils.cmake` (`juce_add_binary_data`; shared code = target com o nome do plugin).
- **F13.** Catch2 v3.16.1, a tag v3 mais recente em `catchorg/Catch2` (`git ls-remote --tags`), licença BSL-1.0. `aberta`. Verificado em 2026-11-05.
- **F14.** CPM.cmake v0.43.2, a tag mais recente em `cpm-cmake/CPM.cmake`, arquivo do release com SHA-256 `49a3bef91ceb65bb66d57255e12d1ffd22abc2f6408fa9fe4534c544a2f232aa` (copiado para `cmake/CPM.cmake`), licença MIT. `aberta`. Verificado em 2026-11-05.
- **F15.** S. Vigna, `splitmix64.c` (domínio público) e a página prng.di.unimi.it (conversão para double uniforme: `(x >> 11) * 0x1.0p-53`); algoritmo de G. L. Steele, D. Lea, C. H. Flood, "Fast splittable pseudorandom number generators", OOPSLA 2014, DOI 10.1145/2714064.2660195 (não lido; citado pelo arquivo). Lidos: as constantes e a função de saída. Os vetores de teste de `tests/test_comum.cpp` vêm de uma implementação independente em Python dessas constantes. `aberta`. Verificado em 2026-11-05.

- **F16.** free-audio, `clap-juce-extensions`, branch `main`, commit `7adee3a1bd4684d4caa5601100e364abccff4b4d` (2026-10-06). O README ainda diz "JUCE6, 7 and 8" e se baseia em CLAP 1.0; `LICENSE.md` é MIT (Paul Walker, 2019–2020). A tag `0.26.0` é de 2022 (acompanha a versão do CLAP), não é release recente. `aberta`. Verificado em 2026-11-05.
- **F17.** free-audio, `clap-validator` release 0.4.1 (2026-07-22), arquivo `clap-validator-0.4.1-127-g152b982-ubuntu-22.04.zip`, SHA-256 `49edadcfb407ea0dd946ce418300e853fbd2660fa4b0d00e4f19ff8eef24ad90`. Baixado; **não executado** nesta sessão (permissão de executar binário baixado negada; ver S1). `aberta`. Verificado em 2026-11-05.

- **F18.** Busca de nome para a ADR-002, 2026-11-05:
  - **KVR Audio** (`kvraudio.com/plugins/search?q=ciphra`): "Nothing found matching your search criteria!".
  - **Winget** (`wingetgui.com/apps/Ciphra-Ciphra`): "Ciphra" 0.1.1 é um app desktop de documentos e notas com criptografia zero-knowledge (Tauri/Convex), MIT, repositório `github.com/miangee21/Ciphra`. Sem relação com áudio.
  - **Nomes próximos**, vistos em resultados de busca e não abertos: AudioCipher (plugin MIDI), FXpansion Cypher2.
  - **Marca US CIPHRAX 99158204:** a página `markinton.com` não carregou (falha de DNS). O status "abandonada em fev. 2026" vem só do snippet: **não verificado**.
  - **Não consultados:** USPTO, EUIPO, INPI-BR. Isto **não** é parecer jurídico. `aberta`.

## Spikes da fase 00 (plano 00-02), verificados em 2026-11-05 no fonte do JUCE 9.0.5 (F12)

- **S1. CLAP com JUCE 9.0.5:** `[medido]` compila e linka no Linux (gcc 13.3). O spike `spikes/clap/` usa o processor do esqueleto, `clap_juce_extensions_plugin(... CLAP_FEATURES instrument drum-machine)` e F16, e gera `CIPHRA spike.clap` com exit 0 e 48/48 passos. O wrapper tem guardas até `JUCE_VERSION >= 0x08000B` (`src/wrapper/clap-juce-wrapper.cpp:23`) e nenhum ramo específico para JUCE 9.

`[medido]` CI run 41978340847 (2026-11-05), job `clap-spike`: compila também em macos-latest. O `clap-validator` 0.4.1 deu o mesmo resultado em Linux e macOS: **44 testes, 27 passaram, 4 falharam, 1 aviso, 12 pulados**.
- **Falhas:**
  - `state-reproducibility-{basic,buffered,binary}`: `clap_plugin_state::load()` devolveu false. O esqueleto não grava estado (`getStateInformation` vazio); estado versionado é AC-F2, fase 05.
  - `param-conversions`: o validador quebrou com "attempt to divide by zero. This is a bug in the validator" (`params.rs:82`). O esqueleto tem 0 parâmetros.
- **Aviso:** `state-invalid-random`, porque o plugin aceitou bytes aleatórios sem quebrar.
- **Passaram:** os testes de carga, processamento, parâmetros por fuzz e transporte.

Conclusão para a ADR-012: a via clap-juce-extensions é **viável** com JUCE 9.0.5 (compila nos dois SOs e passa nos testes de processo e transporte). As falhas restantes dependem do estado e dos parâmetros da fase 05. Rodar o validador de novo nessa fase.
- **S2. `MidiBuffer::ensureSize` e `addEvent`:** `[fato]`
  - `ensureSize(n)` chama `Array<uint8>::ensureStorageAllocated(n)` (`juce_MidiBuffer.cpp:123`).
  - `addEvent` (`juce_MidiBuffer.cpp:139–165`) chama `data.insertMultiple(offset, 0, numBytes + 6)`, que vai a `ArrayBase::createInsertSpace` e a `ensureAllocatedSize(numUsed + n)` (`juce_ArrayBase.h:449–451`). Só realoca se `numUsed + n > numAllocated` (`juce_ArrayBase.h:240–243`, crescimento ×1,5 + 8). Portanto **não realoca enquanto o total de bytes couber na capacidade reservada**.
  - `clear()` usa `clearQuick` e mantém a capacidade (`juce_MidiBuffer.cpp:122`).
  - Cada evento custa (bytes da mensagem + 6) bytes: nota on/off de 3 bytes → 9 bytes.
  - O plugin **não controla** a capacidade do buffer que recebe. Os wrappers reservam 2048 bytes em `prepareToPlay`: VST3 em `juce_audio_plugin_client_VST3.cpp:3844`, AU em `juce_audio_plugin_client_AU_1.mm:276–278`; AUv3 e AAX também com 2048, LV2 com 8192.
  - Consequência para a fase 01: pior caso de 4 rolos × golpes por bloco × 2 eventos × 9 bytes + MIDI de entrada precisa caber em 2048 bytes, ou o `addEvent` aloca no audio thread. Exemplo: 4 × 28 golpes × 18 bytes = 2016 bytes num bloco de 4096 amostras a 48 kHz com Δt_min = 3 ms. `[recomendação]` limitar os eventos emitidos por bloco por um orçamento de bytes e descartar com contador (base 20 C5).
- **S3. `IS_MIDI_EFFECT` e MIDI out em AU instrumento:** `[fato]`
  - O tipo principal do AU é escolhido em `JUCEUtils.cmake:1887–1899`:
    - `IS_MIDI_EFFECT` → `kAudioUnitType_MIDIProcessor` (`aumi`);
    - senão `IS_SYNTH` → `kAudioUnitType_MusicDevice` (`aumu`);
    - senão `NEEDS_MIDI_INPUT` → `MusicEffect`;
    - senão `Effect`.
  - Em `juce_audio_plugin_client_AU_1.mm:91–106`, `pluginIsMidiEffect` força produzir e aceitar MIDI. Com `JucePlugin_ProducesMidiOutput`, o AU instrumento publica `kAudioUnitProperty_MIDIOutputCallbackInfo/Callback` (`:461–481`). O wrapper AU **suporta** MIDI out num `aumu`.
  - VST3: `IS_MIDI_EFFECT` não altera a categoria (`JUCEUtils.cmake:1867–1872`: synth → "Instrument Synth", senão "Fx"), e o wrapper VST3 não referencia `JucePlugin_IsMidiEffect`. A saída MIDI do VST3 depende só de `JucePlugin_ProducesMidiOutput` (`juce_audio_plugin_client_VST3.cpp:3693`).
  - **[pendente]** se cada host (Logic, GarageBand) aceita MIDI out de um `aumu`: é comportamento de host, não verificável no fonte.
- **S4. `AudioPlayHead::PositionInfo` na 9.0.5:** `[fato]` bate com F7 (`juce_AudioPlayHead.h:297–393`).
  - Getters com `Optional`: `getTimeInSamples`, `getTimeInSeconds`, `getBpm`, `getTimeSignature`, `getLoopPoints`, `getBarCount`, `getPpqPositionOfLastBarStart`, `getFrameRate`, `getPpqPosition`, `getEditOriginTime`, `getHostTimeNs`.
  - **Diferença em relação a F7:** `getIsPlaying`, `getIsRecording` e `getIsLooping` devolvem `bool`, não `Optional` (`:376–391`).
  - `AudioPlayHead::getPosition()` devolve `Optional<PositionInfo>` (`:537`). SPEC §3.5 continua válida: tratar a ausência do `PositionInfo` inteiro e de cada campo.

## Fases de Schroeder (plano 02-02), verificado em 2026-11-06
- **Primária:** M. R. Schroeder, "Synthesis of low-peak-factor signals and binary sequences with low autocorrelation", *IEEE Trans. Information Theory*, IT-16(1), pp. 85–89, jan. 1970, DOI 10.1109/TIT.1970.1054411 — `institucional`. `[fato]` registro bibliográfico (IEEE Xplore 1054411, dblp). **Texto integral não lido** (paywall); só o resumo: fórmula de fases para fator de crista baixo e variante binária.
- **Secundárias lidas (fórmula):**
  - Remley et al. (NIST), "Phase Detrending for Measured Multisine Signals", Example 3 e Tabela 3: φ_k = −π·k(k−1)/N, k = 1..N, amplitudes iguais, espaçamento Δf constante; atribuída a Pintelon & Schoukens (2001). https://tsapps.nist.gov/publication/get_pdf.cfm?pub_id=31320
  - Ojarand & Min, "Recent Advances in Crest Factor Minimization of Multisine", *Elektronika ir Elektrotechnika* 23(2), 2017, DOI 10.5755/j01.eie.23.2.18001, §I.A eq. (2)–(3): forma geral Φ_i = Φ_1 − 2π·Σ_{l<i}(i−l)·p_l (p_l potência relativa); a forma quadrática só vale com potências iguais.
  - Shibasaki et al., ICTSS 2018, Figs. 24–30: CF ≈ 1,70–1,89 (N = 4..128) com amplitudes planas; fases aleatórias ≈ 4.
- **Pendentes (não citar como fato):** Boyd, "Multitone signals with low crest factor", *IEEE Trans. Circuits Syst.* CAS-33(10), 1986, DOI 10.1109/TCS.1986.1085837 (PDF escaneado, não extraído); Pintelon & Schoukens, *System Identification*, IEEE Press, 2001 (seção não verificada).
- **Linhas deslocadas** f_r = (k₀ + m·r)·Δf: nenhuma fonte trata explicitamente. `[recomendação]` o envelope complexo só depende das amplitudes, fases e espaçamento; o deslocamento k₀ é translação em frequência, então usa-se o índice relativo r. `[medido]` CF do sinal real com k₀ ≫ R tende a √2·CF do envelope (~1,9 com R = 64).
- `[medido]` no cenário do AC-T2 (scratchpad, 2026-11-06): ver `phases/02-tinta/02-02-APPLY-LOG.md`.

## Hermite de 4 pontos (plano 03-01), verificado em 2026-11-06
- **Primária, lida integralmente:** O. Niemitalo, *Polynomial Interpolators for High-Quality Resampling of Oversampled Audio*, revised version, out. 2001 (autopublicado; a capa permite distribuir e usar livremente). http://yehar.com/blog/wp-content/uploads/2009/08/deip.pdf (URL original citada no texto, http://www.student.oulu.fi/~oniemita/DSP/INDEX.HTM, fora do ar).
  - `[fato]` §6.4 pp. 42–43: "4-point, 3rd-order Hermite", x-form: c0 = y0; c1 = ½(y1 − y−1); c2 = y−1 − (5/2)y0 + 2y1 − ½y2; c3 = ½(y2 − y−1) + (3/2)(y0 − y1); avaliação de Horner. Igual a `src/core/golpe/Hermite.h` e `reference/golpe_ref.hermite4`.
  - `[fato]` §2.3 p. 11: resposta ao impulso por partes (spline de Catmull-Rom, α = −½); passa pelos pontos; §2.3 p. 12: C¹ por construção.
  - `[fato]` §5.4 p. 31 e §7 p. 60: "modified SNR" (com oversampling ideal) 23,5 dB a 2×, 44,2 dB a 4×; sem oversampling o texto não dá número (§3 p. 18). Por isso o aliasing da leitura é medido no projeto (`03-01-ALIASING.md`).
  - `[medido]` exata até polinômios de grau 2 (teste AC-1); o paper não afirma isso em texto.
- **Confirmação:** musicdsp.org "Hermite interpollation" (entrada de 2002; variantes de L. de Soras e J. McCartney com os mesmos coeficientes). Nenhum código copiado.

## Escuta (plano 04-06), verificado em 2026-11-07
Pesquisa por subagente (só leitura), conferida nesta sessão pelos identificadores.
- **ABX:** D. Clark, "High-Resolution Subjective Testing Using a Double-Blind Comparator", *J. Audio Eng. Soc.* 30(5), pp. 330–338, maio 1982 — AES E-Library 3839, https://aes2.org/publications/elibrary-page/?id=3839 — `paga`. **Só resumo lido:** comparador duplo-cego, nivelamento, avaliação estatística. Descrição secundária (A/B/X com troca livre, X fixo por tentativa): Wikipedia "ABX test" (lida), que cita Munson & Gardner (1950) como origem.
- **Erros tipo 1/2 em testes de escuta:** L. Leventhal, "Type 1 and Type 2 Errors in the Statistical Analysis of Listening Tests", *J. Audio Eng. Soc.* 34(6), pp. 437–453, jun. 1986 — AES E-Library 5265, https://aes2.org/publications/elibrary-page/?id=5265 — `paga`. **Só resumo lido:** com poucas tentativas, o risco de concluir "inaudível" quando há diferença (tipo 2) é alto. Os números de poder da ADR-019 foram calculados por nós (binomial exato), não tirados do paper.
- **ITU-R BS.1116-3 (02/2015)**, "Methods for the subjective assessment of small impairments in audio systems" — https://www.itu.int/rec/R-REC-BS.1116 — `aberta`, **lida na íntegra**. Método próprio = triplo estímulo com referência oculta (não ABX); usado para condições: ouvintes especialistas e triagem (§3), treino (§4.1, Anexo 3), troca ~40 ms sem clique (§4.2), sessões de 20–30 min com 10–15 tentativas (Anexo 1), fones com equalização difusa e nível casado (§7.3, §8.4.2), nível fixo depois do ajuste por consenso (§6), ruído de fundo ≤ NR 10–15 (§8.3.4.2).
- **ITU-R BS.1534-3 (10/2015)**, MUSHRA — https://www.itu.int/rec/R-REC-BS.1534 — `aberta`, lida em parte (preâmbulo e introdução): para qualidade intermediária; não serve a diferença quase transparente (nosso caso).
- **ITU-R BS.1770-5 (11/2023)**, "Algorithms to measure audio programme loudness and true-peak audio level" — https://www.itu.int/rec/R-REC-BS.1770 — `aberta`, **não lida na íntegra**. **EBU R 128 v5.0 (2023)** — https://tech.ebu.ch/publications/r128 — `aberta`, não lida (tolerâncias não confirmadas).
- **pyloudnorm** 0.2.0 (MIT), https://github.com/csteinmetz1/pyloudnorm; C. J. Steinmetz, J. D. Reiss, "pyloudnorm: A simple yet flexible loudness meter in Python", 150th AES Convention, 2021, Paper 10483. Implementa **BS.1770-4** (não -5): `[pendente]` confirmar que a ponderação K e o gating não mudaram na -5. Licença MIT compatível com GPLv3 (ADR-001); usado só nas ferramentas de escuta (`tools/escuta`), fora do plugin.

## Mascaramento (plano 04-07), verificado em 2026-11-30
Pesquisa por subagente (só leitura) e leitura nesta sessão das páginas citadas do relatório de Kabal.
- **P. Kabal, "An Examination and Interpretation of ITU-R BS.1387: Perceptual Evaluation of Audio Quality"**, TSP Lab, McGill University, v2, 2003-12-08, 96 p. — https://www.mmsp.ece.mcgill.ca/Documents/Reports/2002/KabalR2002v2.pdf — `aberta`. **Lidos nesta sessão:** §2.1–2.9 (pp. 3–14: janela, DFT, calibração de 92 dB SPL e G_L, orelha, bandas em Bark, ruído interno, espalhamento em frequência e no tempo), §5.1 (p. 32, borda dos dados), §5.5 (pp. 41–43, mascaramento, NMR, Total NMR_B, RelDistFrames_B com 1,5 dB), §6.8 (pp. 58–59, início e fim). Base de `reference/mascaramento_ref.py`. Observação: no centro da banda (eq. 11) o texto imprime a diferença das bordas sobre 2; o oráculo usa a média, que é o que as Figs. 2, 5 e 12 mostram `[interpretação]`. Os apêndices F–H trazem código MATLAB sem licença declarada: só leitura, nada copiado.
- **ITU-R BS.1387** (PEAQ): versões -0 (1998), -1 (2001), **-2 (05/2023, em vigor)** — https://www.itu.int/rec/R-REC-BS.1387 — `aberta` pela política da ITU-R, **não baixada nem lida** (o download respondeu HTML). As bordas de banda tabeladas não foram comparadas; vale o acordo de ≤ 0,003 Hz entre a fórmula e as tabelas relatado por Kabal §2.6.
- **T. Painter, A. Spanias, "Perceptual Coding of Digital Audio"**, *Proc. IEEE* 88(4), 2000, §II-F (pp. 461–466, modelo psicoacústico 1 do MPEG-1) e pp. 457–458 (assimetria: ruído mascara tom com SMR mínimo de ~4 dB; tom mascara ruído com ~24 dB) — https://www.ee.columbia.edu/~dpwe/e6820/papers/PaintS00-pcpcod.pdf — `aberta`, lido pelo subagente. Não usado no cálculo; só contexto.
- **P. M. Delgado, J. Herre, "Can we still use PEAQ? A Performance Analysis of the ITU Standard for the Objective Assessment of Perceived Audio Quality"**, QoMEX 2020 — https://arxiv.org/abs/2212.01467 — `aberta`, lido pelo subagente: limitações do PEAQ fora dos codecs da época (extensão de banda, codificação paramétrica). Base da ressalva do AC-E1a.
- **GstPEAQ** (M. Holters), https://github.com/HSU-ANT/gstpeaq, commit `7397e49` (2024-07-08), **LGPL-2 ou posterior** (COPYING e cabeçalhos, conferido em 2026-11-30). Compilado fora do repositório (scratchpad, gcc direto contra GStreamer 1.24.2) só para comparação numérica: Total NMR_B e RelDistFrames_B batem com o oráculo (APPLY-LOG do 04-07). Nenhum código copiado.
- **PQevalAudio** (P. Kabal, MATLAB), https://www.mmsp.ece.mcgill.ca/Documents/Software/ — **sem licença** no pacote nem na página: só leitura.
- **AQUA-Tk** (porte Python do peaqb), https://github.com/Ashvala/AQUA-Tk, GPL-3.0, marcado "in development": não usado. **peaqb** (SourceForge), GPLv2 pela listagem `[não verificado]`: não usado. Não há pacote PEAQ no PyPI (peaq, pypeaq, peaqpy, pyPEAQ inexistentes em 2026-11-30).

## UI e fontes (plano 05-06), verificado em 2026-12-25
- **Fontes embutidas** (ADR-029), todas do repositório google/fonts, commit `ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9`, arquivos sem modificação, em `resources/fontes/` com o OFL.txt de cada família. Licença lida no OFL.txt baixado: **SIL Open Font License 1.1** nas cinco. Condições relevantes (OFL 1.1): 1, não vender a fonte sozinha; 2, aviso de copyright e licença acompanham cada cópia (OFL.txt no repositório e no "Sobre"); 3, Reserved Font Name só em versões modificadas (não há modificação); 5, a fonte continua sob a OFL dentro de outro software (o plugin segue GPLv3).
  - Archivo Narrow (`ofl/archivonarrow/ArchivoNarrow[wght].ttf`, variável, eixo wght) — Copyright 2019 The Archivo Project Authors.
  - JetBrains Mono (`ofl/jetbrainsmono/JetBrainsMono[wght].ttf`, variável) — Copyright 2020 The JetBrains Mono Project Authors.
  - Caveat (`ofl/caveat/Caveat[wght].ttf`, variável) — Copyright 2014 The Caveat Project Authors.
  - IBM Plex Sans Condensed (`ofl/ibmplexsanscondensed/`, Regular, Medium, SemiBold, estáticas) e IBM Plex Mono (`ofl/ibmplexmono/`, Regular, Medium) — Copyright © 2017 IBM Corp., Reserved Font Name "Plex".
- **JUCE 9.0.5, APIs da UI** (headers em `build/_deps/juce-src/modules`, lidos nesta sessão):
  - `Typeface::createSystemTypefaceFor(const void*, size_t)` (juce_Typeface.h); `FontOptions::withTypeface`, `withPointHeight` (em-square em px lógicos = font-size do CSS; `Font::setPointHeight`, juce_Font.h), `withVariableSetting(FontVariableSetting{"wght", v})` (juce_FontOptions.h, juce_FontFeatures.h).
  - `Slider::keyPressed` (juce_Slider.cpp): só setas, pelo intervalo; sem Page/Home/End. `SliderCiphra` acrescenta Page ±10 passos e Home/End (E7).
  - `AudioProcessorValueTreeState::{Slider,Button,ComboBox}Attachment`, `ParameterAttachment` (juce_ParameterAttachments.h); `AccessibilityHandler`, `AccessibilityTextValueInterface` (juce_AccessibilityHandler.h).
  - Ordem de foco: `FocusTraverser`/`KeyboardFocusTraverser` ordenam por `setExplicitFocusOrder` antes da posição (testes do próprio juce_FocusTraverser.cpp).
  - `Button::triggerClick` é assíncrono (`postCommandMessage`): os testes chamam `onClick`.
  - `AudioProcessLoadMeasurer` (juce_AudioProcessLoadMeasurer.cpp) usa `SpinLock` com try-lock no callback e lock no `reset`: **não usado**; a carga do bloco é uma EMA própria em atômicos com `Time::getHighResolutionTicks` (`AlimentoUi`).
  - Caches estáticos de fontes e texto (`StoredMemoryFonts`, `GlyphCacheRegistry`) são tocados no desligamento do JUCE: o cache de typefaces da UI é um singleton `DeletedAtShutdown`; nos testes, `plugin_teste.h` os faz nascer antes do inicializador estático.
- **Canvas** da UI (fonte das medidas e cores): `docs/ui/canvas/Main.dc.html`, `Q.dc.html`, `Componentes.dc.html`, `Notas.dc.html` (somente leitura).

## LUPA (plano 05-07), verificado em 2026-12-26
- **JUCE 9.0.5** (headers em `build/_deps/juce-src/modules`, lidos nesta sessão):
  - `juce::String(double, int numberOfDecimalPlaces)` (juce_String.h): só fixa as casas com `numberOfDecimalPlaces > 0`; com 0 escreve a representação completa. `comVirgula(v, 0)` passou a arredondar ao inteiro (bug latente do 05-06 achado no 05-07).
  - `Image::BitmapData::setPixelColour` (juce_Image.h) para rasterizar a revelação; `MouseWheelDetails::deltaY` (juce_MouseEvent.h) para a roda percorrer os N; `KeyPress::isKeyCode` (juce_KeyPress.h); `AccessibilityRole::image` (juce_AccessibilityRole.h) no espectro.
- **Exportar revelação (PNG)**: escritor próprio porque o `PNGImageFormat::writeImageToStream` do JUCE 9.0.5 só escreve RGB/RGBA (`juce_PNGLoader.cpp`, `png_set_IHDR` com `PNG_COLOR_TYPE_RGB[_ALPHA]`) e não escreve tEXt. Estrutura conforme a especificação PNG (W3C Recommendation, 2.ª ed., 2003 = ISO/IEC 15948:2004): assinatura §5.2, layout de chunk §5.3, CRC-32 §5.5 (polinômio refletido 0xEDB88320, registro iniciado em 1s e invertido no fim; código de referência no anexo D), IHDR §11.2.2 (cinza = tipo de cor 0), tEXt §11.3.4.3 (keyword Latin-1 1–79 bytes + NUL + texto), filtro 0 §9.2. IDAT = fluxo zlib (RFC 1950) por `juce::GZIPCompressorOutputStream` com windowBits 0 → MAX_WBITS (`juce_GZIPCompressorOutputStream.cpp`). Conferido: CRC("123456789") = 0xCBF43926 e CRC("IEND") = 0xAE426082 no teste; o PNG é lido de volta pelo libpng do JUCE e por zlib/struct do Python (`tests/png_check.py`).
- **Arquivo (AC-L2)**: `AudioFormatManager::registerBasicFormats` + `createReaderFor(std::unique_ptr<InputStream>)` (o chamador apaga o leitor), `AudioFormatReader::{sampleRate, bitsPerSample, lengthInSamples, numChannels, usesFloatingPointData, read(float* const*, int, int64, int)}` (juce_AudioFormatReader.h); nos testes, `AudioFormat::createWriterFor(std::unique_ptr<OutputStream>&, AudioFormatWriterOptions)` com `withSampleFormat(integral/floatingPoint)` (juce_AudioFormatWriterOptions.h) e `AudioFormatWriter::write(const int**, int)` com inteiros de 32 bits alinhados à esquerda (sem perda em 16/24 bits; `writeFromFloatArrays` escala por 2^(b−1) − 1 e não é sem perda); `juce::Thread::{startThread(Priority), wait(double), notify, signalThreadShouldExit, stopThread}` (juce_Thread.h); `FileChooser::launchAsync`, `FileDragAndDropTarget`.
- **libFLAC embutido no JUCE 9.0.5** (`juce_audio_formats/codecs/flac/`, FLAC 1.5.0 segundo `JUCE_UPSTREAM.txt`): licença BSD de 3 cláusulas da Xiph.Org (`Flac Licence.txt`: Copyright 2000–2009 Josh Coalson, 2011–2023 Xiph.Org Foundation). Compatível com a GPLv3 do plugin (licença permissiva; exige reproduzir o aviso na distribuição binária → entra no "Sobre"/THIRD-PARTY na fase 06) `[fato]`.
- **STFT da LUPA**: as mesmas convenções da `analise::Legibilidade` (Hann periódica, |X|/Σw), que já é igual a `scipy.signal.stft`/`tinta_ref` (plano 05-05). Hop N/4 `[recomendação]`; conferida contra uma DFT direta em double no teste (|Δ| ≤ 2e-11 dB).

## Cargas e presets (plano 05-08), verificado em 2026-12-26
- **JUCE 9.0.5** (headers em `build/_deps/juce-src/modules`, lidos nesta sessão):
  - `ImageFileFormat::loadFrom(InputStream&)` (juce_ImageFileFormat.h:129): formato pelo conteúdo (`findImageFormatForStream`, :113); `PNGImageFormat` e `JPEGImageFormat` (:168, :200) com `usesFileExtension`/`canUnderstand`. A extensão aceita é conferida antes (só .png/.jpg/.jpeg, ADR-031).
  - `Image::BitmapData(img, readOnly)` e `BitmapData::getPixelColour(x, y)` (juce_Image.h:330, :364): cor não pré-multiplicada; o alfa entra na luminância como composição sobre preto.
  - `AudioFormatManager::registerBasicFormats()` (juce_AudioFormatManager.cpp:63): WAV, AIFF e, com `JUCE_USE_FLAC`, FLAC (Ogg Vorbis só com `JUCE_USE_OGGVORBIS`, desligado aqui). Leitura como no 05-07 (`createReaderFor`, `AudioFormatReader::read`).
  - Programas do `AudioProcessor` (`getNumPrograms`, `getCurrentProgram`, `setCurrentProgram`, `getProgramName`, juce_AudioProcessor.h) para os presets; `RangedAudioParameter::getDefaultValue`/`convertTo0to1` para aplicar um preset.
  - `Button::keyPressed` chama `triggerClick`, que entrega o clique por mensagem (assíncrono, juce_Button.cpp): nos testes sem message loop chama-se o `onClick`.
- **Luminância** (ADR-031 (5)): coeficientes 0,2126 / 0,7152 / 0,0722 da Rec. ITU-R BT.709-6 (06/2015), Parte 1, item 3.2 "Derivation of luminance signal" (tabela 3 "Signal format"; item 3.1 é a pré-correção não linear, expoente 0,45), lida no PDF oficial da ITU (itu.int/dms_pubrec/itu-r/rec/bt/R-REC-BT.709-6-201506-I!!PDF-E.pdf) em 2026-12-26 `[fato]`. Aplicados sobre os valores sRGB sem linearizar `[recomendação]`.
- **Energia na banda** (ADR-031 (2)): espectro de potência unilateral (Parseval) por `analise::FftTabelada` com zeros até a potência de 2; conferido contra uma DFT direta do mesmo tamanho (≤ 1e-3). Sem zeros (DFT de n pontos) a fração difere por vazamento nas bordas da banda `[medido]`: 0,18 pp no ruído branco de 2205 amostras, 0,57 pp num seno de 3,3 kHz de 0,05 s.

## Validadores e contratos (plano 06-01), verificado em 2026-12-26
- **pluginval 1.0.4** (Tracktion, GPLv3): release estável de 2024-12-04, a última; a 2.0 está em beta (v2.0.0-beta1 a beta3, de 2026-10-13 a 2026-10-14; API do GitHub `repos/Tracktion/pluginval/releases`). Pela skill plugin-test-harness, a 1.x fica até a 2.0 sair estável. `pluginval_Linux.zip` SHA-256 `c01c49d8063965c4c2dea8324468336768f5c9139e0b1caebde14c2400b55352` `[medido]`, fixado em `cmake/Validators.cmake`. Opções conferidas em `pluginval --help`: `--strictness-level [1-10]`, `--validate-in-process`, `--timeout-ms`, `--skip-gui-tests`, `--output-dir`, `--vst3validator`. O teste "Plugin state restoration" (nível 6 ou mais) foi lido em `Source/tests/BasicTests.cpp` (tag v1.0.4). Ele põe valor aleatório em cada parâmetro, restaura o estado e exige |Δ| ≤ 0,1 no `getValue()`.
- **VST3 SDK v3.8.1_build_84** (Steinberg, **MIT**, LICENSE.txt da tag; última tag `v3.*_build_*` em `git ls-remote` em 2026-12-26). Fornece o `validator` (`public.sdk/samples/vst-hosting/validator`). O JUCE 9.0.5 traz só parte do SDK, sem `samples` (`VST3_SDK/JUCE_UPSTREAM.txt`). O `editorhost` exige `gtkmm-3.0` no Linux e não tem opção para desligar: o ExternalProject remove só o CMakeLists dele. O `audiohost` fica porque os testes do validator incluem `audiohost/source/media/miditovst.h`.
- **JUCE 9.0.5**, lidos para o 06-01:
  - Host VST3 (`juce_VST3PluginFormatImpl.h`): `setStateInformation` (:2844) chama `setComponentStateAndResetParameters`, e `resetParameters` (:2888) relê `getParamNormalized` do controller. `VST3Parameter::getValue` (:2033) devolve o cache.
  - Wrapper VST3 (`juce_audio_plugin_client_VST3.cpp`): `setComponentState` (:1192) copia `getValue()` de cada parâmetro para o controller. Por isso um `AudioParameterBool` com o normalizado bruto em 0,62 restaurava como 0,62 (falha do pluginval no 06-01) → `plugin::alinharAoEstado`.
  - `juce_VST3Common.h`: `validateLayouts` (:595) aceita ponteiro nulo só em barramento inativo do host; `ClientRemappedBuffer`/`setUpInputChannels` copiam o barramento ativo para um scratch ou zeram o inativo. O `processBlock` não recebe ponteiro nulo (base 20 B5 tratado no wrapper).
  - `juce_AudioSampleBuffer.h` `allocateChannels` (:1209): `jassert` de ponteiro não nulo.
  - Standalone: `AudioProcessorPlayer::incomingMidi` privado, sem reserva (juce_AudioProcessorPlayer.h:146; .cpp:242); `MidiBuffer::clear` = `clearQuick` (juce_MidiBuffer.cpp:122). O processor nasce por `createPluginFilterOfType(wrapperType_Standalone)` (juce_StandaloneFilterWindow.h:449), e `AudioProcessor` lê `wrapperTypeBeingCreated` no construtor (juce_AudioProcessor.cpp:52) → ADR-032.

## Benchmark de pior caso (plano 06-02), verificado em 2026-12-26

- `[fato]` `std::chrono::steady_clock` é monotônico em libstdc++ 13 (`is_steady = true`, /usr/include/c++/13/bits/chrono.h:1274). No Linux é implementado sobre `CLOCK_MONOTONIC`. `[medido]` `clock_getres(CLOCK_MONOTONIC)` = 1 ns nesta máquina (WSL2, Ryzen 9 9900X3D).
- `[fato]` `pthread_setaffinity_np(pthread_t, size_t, const cpu_set_t*)` é extensão GNU da glibc (/usr/include/pthread.h:489, glibc 2.39). O CIPHRA_bench só a usa com `--nucleo`.
- `[fato]` A máscara FTZ|DAZ do MXCSR é `0x8040` (bit 15 FTZ, bit 6 DAZ). É a mesma que o JUCE 9.0.5 usa em `FloatVectorOperations::disableDenormalisedNumberSupport` (juce_FloatVectorOperations.cpp:1515), por trás do `ScopedNoDenormals` do adaptador. O caso `nucleo_sem_ftz` limpa esses dois bits, e o `nucleo_ftz` os liga.
- `[fato]` Máquina: modelo em `/proc/cpuinfo` ("model name"). O WSL2 é detectado por "microsoft" em `/proc/version`. No WSL2, o `scaling_governor` não existe (o JSON grava vazio).

## Codec do AC-T6 (plano 06-03), verificado em 2026-12-26
- [fato] ffmpeg 6.1.1-3ubuntu5 (pacote do Ubuntu 24.04 no WSL2), `ffmpeg -version`. Encoders listados por `ffmpeg -encoders`: `libmp3lame` (MP3) e `aac` (AAC nativo do ffmpeg). Comandos do teste: `-c:a libmp3lame -b:a 128k` e `-c:a aac -b:a 128k`; decodificação para `pcm_f32le` na fs do render.
- [medido] O ffmpeg 6.1.1 decodifica MP3 e AAC já sem o atraso do codificador (priming): a correlação cruzada do `t6_codec.py` acha atraso 0 nos dois. O alinhamento fica no script para versões que não descontam.
- [fato] JUCE 9.0.5: `WavAudioFormat::createWriterFor(std::unique_ptr<OutputStream>&, const AudioFormatWriterOptions&)` (juce_AudioFormat.h:145) e `AudioFormatWriterOptions::withSampleFormat(SampleFormat)` (juce_AudioFormatWriterOptions.h:66), usados no render float32 do teste.

## Kit do beta (plano 06-03), verificado em 2026-12-26
- [fato] **Versão:** `juce_add_plugin` herda a `PROJECT_VERSION` quando o alvo não passa `VERSION`. O código está em JUCE 9.0.5, `extras/Build/CMake/JUCEUtils.cmake:1800`: `_juce_set_property_if_not_set(${target} VERSION ${PROJECT_VERSION})`. Daí vêm `JucePlugin_VersionString` e a versão dos bundles. CIPHRA 0.9.0 por decisão do Carlos (PLAN do 06-03).
- [fato] **Caminhos de instalação VST3:** "Plug-in Locations", VST 3 Developer Portal (steinbergmedia.github.io/vst3_dev_portal, Technical Documentation → Locations Format), lido em 2026-12-26.
  - macOS: `~/Library/Audio/Plug-ins/VST3/` e `/Library/Audio/Plug-ins/VST3/`.
  - Windows: `%LOCALAPPDATA%/Programs/Common/VST3/` e `/Program Files/Common Files/VST3/`.
  - Linux: `$HOME/.vst3/`, `/usr/lib/vst3/`, `/usr/lib64/vst3/` e `/usr/local/lib{,64}/vst3/`.
- [recomendação] **Caminho do AU** (`~/Library/Audio/Plug-Ins/Components/` e `/Library/Audio/Plug-Ins/Components/`): base 17 §7. A documentação da Apple não foi lida; conferir num Mac no 06-05.
- [pendente] **`xattr -dr com.apple.quarantine`** e **`killall -9 AudioComponentRegistrar`** para o beta ad hoc: conferir num Mac no 06-05.
- [fato] **Inventário de terceiros:**
  - `JUCE.spdx.json` (JUCE 9.0.5): nome, versão, licença SPDX e origem de cada componente embutido.
  - Inclusão no binário conferida pelos símbolos de `CIPHRA.so` com `nm -C`. Presentes: FLAC__, vorbis_, ogg_, opus_, ope_encoder, op_open, hb_buffer, SBAlgorithm, png_create, jpeg_, WebP, lunasvg, plutovg, inflate e Steinberg. Ausentes: lilv_, b2World, JS_NewRuntime e oboe. Os 18 "choc" eram `juce::Colours::chocolate`.
  - `JUCE_ASIO` vale 0 por padrão (juce_audio_devices.h:134-136).
- [fato] **Lista de licenças da FSF** (gnu.org/licenses/license-list.html), lida em 2026-12-26, com a página truncada em ~40 k de 107 k caracteres.
  - Compatíveis com a GPLv3: Apache-2.0; compatíveis com a GPL: zlib, Modified BSD, Expat, ISC e IJG (com documentação das mudanças).
  - AGPLv3: "technically not compatible with GPLv3 in a strict sense"; a combinação vale pela seção 13 das duas licenças.
  - libpng, MIT-Modern-Variant e OFL 1.1 não estavam no trecho lido [pendente].

## CLAP (plano 06-04), verificado em 2026-12-26
- **F16 (atualizada).** free-audio `clap-juce-extensions`, `main` em `b37119e4ddf7da3cc386370ae51831c6b37c0333` (2026-12-24), lido via API do GitHub. Entre o commit do spike (`7adee3a`) e este: CLAP 1.2.10 e clap-helpers novos (#197), rescan de parâmetros depois de carregar estado (#194), CI com JUCE 7, 8 e 9 (#202), bypass com `CLAP_PARAM_IS_BYPASS` (#203), valor digitado em UTF-8 (#205). Submódulos: `clap` `195b42a004144fab0b3cf95e9c067187d15365b7`, `clap-helpers` `a380c978f429103e08afc1d17e9efbf3e3c96ee2`. `LICENSE.md` do commit: MIT (Paul Walker, 2019–2020). `[fato]`
- **Palavras-chave de `clap_juce_extensions_plugin`:** `cmake/ClapTargetHelpers.cmake:3-4` do commit (CLAP_ID, CLAP_FEATURES, CLAP_PROCESS_EVENTS_RESOLUTION_SAMPLES (padrão 0 = bloco inteiro), CLAP_ALWAYS_SPLIT_BLOCK (padrão 0), CLAP_USE_JUCE_PARAMETER_RANGES (padrão OFF) etc.). `[fato]`
- **Wrapper, caminho de áudio** (`src/wrapper/clap-juce-wrapper.cpp` do commit): `activate` chama `prepareToPlay` e `midiBuffer.ensureSize(2048)` (l. 945), a mesma capacidade dos wrappers VST3/AU (S2); `process` (l. 1612–1881) monta `AudioBuffer` sobre os ponteiros do host sem alocar e repassa o `MidiBuffer` ao `processBlock`; as notas de saída vão por `try_push` (l. 1865). Parâmetros: `setValue` + `sendValueChangedMessageToListeners` (l. 1546–1558), que pega o `listenerLock` do JUCE (`juce_AudioProcessorParameter.cpp:113`, JUCE 9.0.5), o mesmo caminho do wrapper VST3 (`juce_audio_plugin_client_VST3.cpp:3600` → `setValueNotifyingHost`). Sysex de entrada vira `MidiMessage` (l. 1979), que aloca acima do armazenamento interno. `[fato]`
- **Caminhos de instalação do CLAP:** comentário de `include/clap/entry.h` do submódulo `clap` (1.2.10, `CLAP_VERSION_*` em `include/clap/version.h:23-25`). Linux `~/.clap`, `/usr/lib/clap`; Windows `%COMMONPROGRAMFILES%\CLAP`, `%LOCALAPPDATA%\Programs\Common\CLAP`; macOS `/Library/Audio/Plug-Ins/CLAP`, `~/Library/Audio/Plug-Ins/CLAP`; mais a variável `CLAP_PATH`. Licenças MIT de `clap` e `clap-helpers` (Alexandre Bique, 2021) lidas nos submódulos. `[fato]`
- **F17 (executado).** `clap-validator` 0.4.1, mesmo arquivo e SHA-256 do F17 (`49edadcf…ad90`, conferido de novo); `--version` → `clap-validator 0.4.1`. `[medido]`

## Validadores macOS/Windows e hosts reais (plano 06-05), verificado em 2026-12-27
- **pluginval 1.0.4, zips de macOS e Windows** (release `v1.0.4` de Tracktion/pluginval, lista de assets pela API do GitHub; o release não publica digest). SHA-256 `[medido]` sobre o download: `pluginval_macOS.zip` `3c4c533b…29f` (binário em `pluginval.app/Contents/MacOS/pluginval`, modo 755 no zip), `pluginval_Windows.zip` `c08e61ce…5ab` (`pluginval.exe` na raiz). Não executados aqui.
- **clap-validator 0.4.1, zips de macOS e Windows** (release `0.4.1` de free-audio/clap-validator). SHA-256 `[medido]` e igual ao `digest` que o GitHub publica para cada asset: `…-macos-universal.zip` `bbec8cd7…ba9f1` (traz um `.tar.gz` com `binaries/clap-validator`), `…-windows.zip` `d935c3af…c0c10` (`clap-validator.exe` na raiz). Não executados aqui.
- **Tipos AU do JUCE 9.0.5:** `extras/Build/CMake/JUCEUtils.cmake`, l. 1891–1899: `IS_MIDI_EFFECT` → `kAudioUnitType_MIDIProcessor` (`aumi`), senão `IS_SYNTH` → `kAudioUnitType_MusicDevice` (`aumu`). Com os códigos da ADR-002/ADR-027: `auval -v aumu Cphr Lavd` (CIPHRA) e `auval -v aumi CphQ Lavd` (CIPHRA-Q). `[fato]`
- **Runtime do MSVC:** o JUCE 9.0.5 escolhe as bibliotecas pela propriedade `MSVC_RUNTIME_LIBRARY` do alvo (`JUCEModuleSupport.cmake`, l. 424–428); `CMAKE_MSVC_RUNTIME_LIBRARY` vale com a política CMP0091 em NEW (CMake ≥ 3.15; o projeto pede 3.25). `[fato]` Runtime estático no pacote do Windows: `[recomendação]`.
- **Comportamento do loop no plugin:** o salto reconstrói os rolos a partir do PPQ atual (SPEC §3.5 item 3). Com L maior que o loop, a volta é a união do rolo do compasso com a cauda do rolo do compasso anterior. `[medido]` em `tests/test_plugin_hosts.cpp`: 83 golpes por volta, a ±1 amostra do modelo, em 48 e 44,1 kHz e em 3 padrões de bloco.
- **Hosts (Ableton Live, Reaper, GarageBand):** menus, roteamento, gravação contínua com loop e taxas aceitas, como estão no `docs/beta/ROTEIRO-06-05.md`, são `[pendente]` até o Carlos rodar. Nenhuma documentação de host foi lida neste plano.

## Distribuição pelo GitHub (plano 06-06), verificado em 2026-12-27

Pesquisa por subagente (só leitura) e conferência local; usada no INSTALAR/INSTALL.en, nos guias do testador, nos
formulários de issue e nos workflows. "NÃO ACHADO" = sem fonte oficial; o texto correspondente está `[pendente]` ou
`[recomendação]`.

| Tema | Fonte | O que sustenta |
|---|---|---|
| Gatekeeper, macOS 15 | Apple, "Safely open apps on your Mac", support.apple.com/en-us/102445; Apple Developer News 2024-08-06 (developer.apple.com/news/?id=saqachfa) | Ajustes do Sistema → Privacidade e Segurança → "Abrir Mesmo Assim"; desde o Sequoia, Control-clique → Abrir não contorna o Gatekeeper |
| Quarentena em bundles de plugin extraídos de ZIP | NÃO ACHADO (Apple Platform Security só fala do rastreio de origem, sem o atributo) | `xattr -dr com.apple.quarantine` = `[recomendação]` (fontes de terceiros: eclecticlight.co) |
| Mark of the Web, Desbloquear | Microsoft Learn, `Unblock-File` (PowerShell 7.6): remove o Zone.Identifier, igual ao "Desbloquear" das Propriedades | Desbloquear o ZIP antes de extrair. A herança da marca pelos arquivos extraídos: NÃO ACHADO na Microsoft (SANS ISC, Sophos) |
| SmartScreen "Mais informações → Executar assim mesmo" | Microsoft Learn descreve o aviso de reputação, não os botões: NÃO ACHADO | Texto `[pendente]` |
| SHA-256 | Microsoft Learn, `Get-FileHash` (padrão SHA256, saída em maiúsculas) | Conferência no Windows. `shasum -a 256` / `sha256sum -c`: man pages, não lidas nesta pesquisa |
| Ableton Live 12 | ableton.com/en/live-manual/12/using-plug-ins/ | Settings → Plug-Ins: "Use VST3 Plug-In System Folders", "Use Audio Units", Rescan (Alt/Option = refazer tudo); manual sem CLAP |
| REAPER | Guia do usuário (dlx.reaper.fm/userguide), lido por trechos | Preferences → Plug-ins → VST → Re-scan / Clear cache and re-scan; LV2/CLAP; CLAP desde 6.71 (parcial → `[pendente]`) |
| Bitwig Studio 5 | bitwig.com/userguide/latest (dashboard) | Settings → Locations → Plug-in Locations; CLAP e "Prefer CLAP over VST"; botão de nova busca não documentado |
| FL Studio 2024.1+ | image-line.com, manual "basics_externalplugins" | Options → Manage plugins → Verify plugins → Find installed plugins; CLAP desde 2024.1; busca por modo (nativo/Rosetta) |
| Cubase 14/15 | steinberg.help, Cubase Pro 14.0 "VST Plug-in Manager" | Studio → VST Plug-in Manager → Rescan All (15: "Scan for new and blocked plug-ins") |
| Logic Pro | support.apple.com/en-us/122179 e guia do Logic (lgcp9e26ef17) | Plug-in Manager → Reset & Rescan Selection → Full Audio Unit Reset. GarageBand: NÃO ACHADO |
| Issue forms | docs.github.com: "Syntax for issue forms", "Syntax for GitHub's form schema", "Configuring issue templates" | Chaves name/description/body; tipos; `validations.required` só em repositório público; `config.yml` só vale na branch padrão |
| Runners do GitHub Actions | github.com/actions/runner-images (README; anúncios #13518, #14254, #15456; Windows2022-Readme) | `macos-14` aposentado em 2026-11-02 → `macos-15`; `ubuntu-22.04` encerra em 2027-04-17; `windows-2022` com VS 2022 17.14, Git Bash, Chocolatey e CMake 3.31.6 |
| Visibilidade e Actions | docs.github.com: "Setting repository visibility"; "Managing GitHub Actions settings for a repository" | Consequências de tornar público (código, forks, logs do Actions); aprovação de workflows de PR de fork; GITHUB_TOKEN só leitura por padrão |
| Mínimos de sistema | README do JUCE 9.0.5 (`build/_deps/juce-src/README.md`, "Deployment Targets", l.105–109) | macOS 10.11, Windows 10 1607, Linux distribuições correntes; o pacote fixa macOS 11.0 (`empacotar.sh`) |
| Dependências no Linux | `ldd` local (06-06) e `juce_XSymbols_linux.h` l.668 | Plugin liga em fontconfig/freetype; Standalone também em libasound; X11 aberto por `DynamicLibrary` |
| Botão Options do Standalone | `juce_StandaloneFilterWindow.h` l.655, l.835 | "Options" → "Audio/MIDI Settings..." |

## Pendentes de leitura (não citar como fato até ler)
- Microsoft Learn, "Use UTF-8 code pages in Windows apps" (`activeCodePage` no manifesto): usado em `tests/utf8.manifest` (06-06); validado pelo resultado do CI Windows, página não relida nesta sessão.
- M. R. Schroeder (1970), texto integral (ver "Fases de Schroeder" acima) — `institucional`.
- E. Zwicker, H. Fastl, *Psychoacoustics: Facts and Models* — mascaramento simultâneo e temporal — `paga`.
- ISO/IEC 11172-3, anexo de modelos psicoacústicos — `paga`; necessário se o VÉU virar modelo de mascaramento real.
- Clark 1982 e Leventhal 1986, textos integrais (ver "Escuta" acima) — `paga`.
- ITU-R BS.1770-5 e EBU R 128 v5, textos integrais — `aberta`.
- Licenças de Eigen (MPL-2.0), pocketfft, LTFAT/PHASERET.

## Base de conhecimento do projeto (usada)
`10` §4, §5, §7, §8, §11 · `13` §6, §8 · `16` §1, §3, §4, §5 · `17` §1–§5 · `18` §4 · `20` A–E · `21` §1–§3.
