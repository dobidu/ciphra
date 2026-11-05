# 16 — Engenharia de plugins (área G)

**Escopo.** Modelo de threads, ciclo de vida, parâmetros e automação, estado e presets, latência/PDC, sidechain, MIDI 2.0/MPE, e padrões de código real-time-safe. Formatos e licenças ficam em `21`; o checklist operacional em `20`.

**Data de verificação.** 2026-11-04. Esta versão cobre com fonte primária o modelo VST3 e CLAP; as subseções marcadas [pendente] serão expandidas na próxima rodada (JUCE `AudioProcessor`, AU, MIDI 2.0/MPE em detalhe, PDC).

**Convenções.** `[fato]` com fonte; `[recomendação]` opinião minha com justificativa; `[pendente]` não verificado.

**Lista de fontes.** R1–R9 como em `20-checklist-real-time-safety.md`, mais:
- G1. Steinberg, VST 3.8.0 e 3.8.1 release notes (ver `21`, S4 e S5).
- G2. CLAP, `ChangeLog.md` (ver `21`, S8).
- G3. CLAP, README oficial, seção "Fundamental extensions" e "Deeper Host integration": https://github.com/free-audio/clap (lido em 2026-11-04).

---

## 1. Arquitetura processor / controller

`[fato]` VST3 separa o plugin em processor (`IComponent` + `IAudioProcessor`) e edit controller (`IEditController`); a separação permite ao host rodar os dois em contextos diferentes, até em máquinas diferentes, e desacopla a taxa de atualização da GUI da automação sample-accurate. Um plugin que suporta isso seta `Vst::kDistributable`; se não setar, o host não pode separá-los (R2, "Basic Concept"). `[fato]` O host pode processar sem instanciar o controller; o plugin deve estar preparado para isso (R2, nota em "Basic Concept").

`[fato]` Comunicação padrão: parâmetros vão controller→host→processor via `IParameterChanges` no `process`; o processor devolve mudanças via `ProcessData::outputParameterChanges`, que o host repassa ao controller com `setParamNormalized`. Comunicação privada vai por `IConnectionPoint`/`IMessage`, **nunca** de dentro do `process` (R2, "Communication between the components").

`[fato]` CLAP tem um único objeto `clap_plugin` com extensões; `gui`, `params`, `state`, `audio-ports`, `note-ports`, `latency`, `tail`, `render` são as fundamentais; `thread-check`, `thread-pool`, `log`, `timer-support`, `posix-fd-support` são de suporte (G3). `[fato]` Threads são simbólicas: main-thread (eventos de GUI; não RT) e audio-thread (determinística; funções `[audio-thread]` não concorrentes para a mesma instância; o host pode usar threads de SO diferentes) (R5).

`[recomendação]` Projetar o DSP como objeto puro sem dependência de framework (interface `prepare(sr, maxBlock)`, `reset()`, `process(ctx)`), e os adaptadores VST3/CLAP/AU como cascas finas. Justificativa: facilita testes de golden file (área H), portabilidade para Faust/Cmajor na pesquisa de clonagem, e reduz a superfície que precisa passar pelo checklist `20`.

## 2. Ciclo de vida (VST3) e o que pode acontecer em cada estado

`[fato]` Estados: Factory → Created → Initialized → (Connected) → Setup Done → Activated → Processing; `setActive(true/false)` alterna Setup Done↔Activated; `setProcessing(true/false)` alterna Activated↔Processing. Só `process` (estado Processing) corre na audio thread; `setProcessing` pode vir de qualquer uma das duas (R3; R4).

`[fato]` Configuração (`setupProcessing`, `setBusArrangements`) só é permitida com o processor inativo; `setActive(true)` sinaliza que toda configuração terminou (R2, "IAudioProcessor", itens 1–2).

`[recomendação]` Mapear para JUCE: `prepareToPlay` ≈ `setupProcessing`+`setActive(true)`; `reset()` ≈ `setProcessing(true)`; `releaseResources` ≈ `setActive(false)`. **[pendente]** confirmar na documentação JUCE antes de fixar.

## 3. Parâmetros e automação sample-accurate

`[fato]` Em VST3, mudanças chegam em filas por parâmetro (`IParamValueQueue`) com offset em samples dentro do bloco; GUI e automação usam o mesmo mecanismo (R2, "Parameters & Automation"). `[fato]` Para gravação de automação funcionar, o controller deve chamar `beginEdit`/`performEdit`/`endEdit` na ordem e **na UI thread**; `IComponentHandler2` (VST 3.1) permite agrupar edições com `startGroupEdit`/`finishGroupEdit` (R2, "The Editing Part › Parameters").

`[fato]` Em CLAP, `params.h` da 1.2.10 esclarece `CLAP_PARAM_IS_BYPASS`, e drafts recentes incluem `param-origin` (valor de origem para indicação visual) e `param-hovered` (G2, 1.2.9 e 1.2.10).

`[recomendação]` Implementar o DSP com **smoothing por sub-bloco**: dividir o bloco nos offsets de evento e interpolar linearmente (ou exponencialmente para ganhos em dB) entre pontos. Justificativa: usa a informação sample-accurate que o host entrega (R2) sem custo por sample; evita zipper noise. Custo: O(número de eventos) por bloco. **[pendente]** equações e referência de literatura para smoothing (área B).

## 4. Estado, presets e versionamento

`[fato]` VST3: `IComponent::getState/setState` guardam o modelo DSP; `IEditController::getState/setState` guardam só ajustes de GUI; ao restaurar, o host passa o estado do processor **primeiro** ao processor e depois ao controller (`setComponentState`), e o controller não pode disparar callbacks de `IComponentHandler` durante isso; depois o host rescaneia os parâmetros (R2, "Persistence"). `[fato]` Após criação, o host sincroniza o controller a partir do estado do processor (R2, "Standard communication").

`[fato]` CLAP: `state` e `state-context` (contexto: preset, duplicata, projeto); a factory `plugin-state-converter` (estabilizada na 1.2.0) oferece mecanismo de conversão de estado entre versões/plugins; drafts 1.2.9 permitem salvar/carregar estado em thread de fundo (`background-state-context`) (G2, G3).

`[recomendação]` Versionar o estado com um inteiro de esquema no início do blob e migradores encadeados; nunca serializar índices de parâmetro, sempre IDs estáveis. Justificativa: VST3 3.7.11 introduziu `IRemapParamID` justamente para plugins que substituem outros e precisam remapear IDs (ver `21`, notas de 3.7.11 em S-lista do fórum Steinberg) — o problema é real o bastante para ter API.

`[fato]` `setState` em VST3 é, pelo modelo, chamada da UI thread (R2) — mas há hosts que a chamam de outra thread em render offline (relato no fórum JUCE, "Hosted VST3: threading issue"; **[pendente]** confirmar na FAQ "Processing" do portal VST3 que menciona get/setState na processing thread em contexto offline). `[recomendação]` tratar `setState` como potencialmente concorrente ao `process`: desserializar em objeto imutável e publicar por ponteiro atômico (padrão C3 em `20`).

## 5. Latência e PDC

`[fato]` CLAP: `latency.h` exige que o plugin esteja ativado para informar latência (G2, "Changes in 1.2.0 › Documentation"). **[pendente]** VST3 `getLatencySamples`/`kLatencyChanged` e JUCE `setLatencySamples`: ler documentação. `[recomendação]` reportar latência apenas em `prepare`/`activate` e, se mudar com parâmetro (ex.: look-ahead), pedir restart ao host em vez de mudar silenciosamente.

## 6. Sidechain e barramentos

`[fato]` VST3: barramentos podem ser ativados/desativados pelo host; um barramento desativado não deve ser processado, mas o host ainda fornece a estrutura de buffer para ele (R2, "IComponent" item 4 e "Audio Buffers"). `[fato]` CLAP: `audio-ports`, `audio-ports-config`, `configurable-audio-ports` e `audio-ports-activation` (estabilizadas na 1.2.0) cobrem configuração e ativação de portas (G2, G3).

## 7. MIDI 2.0, MPE e Note Expression

`[fato]` VST3 3.8.0: `IMidiLearn2` e `IMidiMapping2` substituem `IMidiLearn`/`IMidiMapping` para MIDI 2.0; 3.8.1 adiciona IDs de Note Expression para Per-Note Controllers e Attributes, e `NoteOnOrchestralArticulation::IInfo` para o perfil de articulação orquestral (G1). `[fato]` CLAP removeu `midi-mappings` draft na 1.2.0 por considerar que "MIDI2 seems to do it better" (G2). **[pendente]** detalhar UMP, per-note controllers e mapeamento MPE→note expression com a especificação MMA.

## 8. Padrões de código real-time-safe

Resumo operacional (detalhes e fontes em `20`):
1. Nada de alocação, lock, I/O ou chamada de SO na audio thread (R1, "In summary"; R2; R5).
2. `std::atomic` para escalares; FIFO SPSC para fluxos; estruturas imutáveis trocadas atomicamente para grafos (R6, intro e "Summary").
3. Se lock for inevitável: `try_lock` + fallback na audio thread; back-off progressivo (spin → pause → um yield) na outra (R6).
4. Pior caso > caso médio; amortizar reinicializações (R1).
5. FTZ/DAZ por thread, restaurando ao sair (R8).
6. Bibliotecas: `farbot` (Renn-Giles) e `crill` (Doumler) implementam esses padrões — **[pendente]** verificar licenças e estado de manutenção.

## 9. Lacunas desta versão (vão para `99`)
- JUCE `AudioProcessor` (threading de `processBlock`, `prepareToPlay`, `setLatencySamples`, `AudioProcessorValueTreeState`).
- AU/AUv3: `AUAudioUnit`, `kAudioUnitProperty_Latency`, render thread.
- PDC: comportamento de hosts.
- MIDI 2.0/MPE em profundidade.
- Vídeos R7 (números de custo de primitivas).
