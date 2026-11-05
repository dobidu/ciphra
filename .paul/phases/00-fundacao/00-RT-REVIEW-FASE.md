# Revisão de real-time safety — fechamento da fase 00

Skill: `rt-safety-reviewer` · Data: 2026-11-05 · Base: `00-01-RT-REVIEW.md` · Checklist: `docs/base/20-checklist-real-time-safety.md`.

**Veredito:** aprovado com S3. Nenhum achado novo; RT-02 e RT-03 continuam como contrato para a fase 01.

## Escopo

- **Código do caminho de áudio, depois do 00-01:** `git diff 95b50db HEAD -- src/core src/plugin/CIPHRAProcessor.{h,cpp}` vem **vazio**. O 00-02 mudou só `src/plugin/CMakeLists.txt` (AU no macOS; comentário dos códigos), CI, testes e documentação.
- **Formatos agora compilados:**
  - VST3 e Standalone (Linux, macOS);
  - AU (macOS, CI run 41980861722);
  - CLAP só no spike, fora do build principal.

## O que mudou na análise

| Item | Avaliação |
|---|---|
| AU (`juce_audio_plugin_client_AU_1.mm`) | Chama o mesmo `processBlock`. O wrapper reserva 2048 B de MIDI em `prepareToPlay` (`:276–278`). Nosso `midi.clear()` usa `clearQuick` e não libera memória (00-01). Sem achado. |
| B3 (`numSamples == 0`) | `AudioBuffer::clear()` com 0 amostras chama `FloatVectorOperations::clear(ptr, 0)`, que não faz nada. Sem achado. |
| S2 (MidiBuffer, FONTES) | **Contrato para a fase 01, não achado atual.** O esqueleto não emite MIDI. Quando a QUEDA emitir golpes, o total de bytes por bloco precisa caber nos 2048 B que o wrapper reservou, ou `addEvent` realoca no audio thread (base 20 A1). Exigir orçamento de bytes com descarte contado (base 20 C5) no plano da fase 01. |

## Achados

Nenhum novo. Os 3 do 00-01 continuam: RT-01 corrigido; RT-02 e RT-03 (S3, contratos do TriploBuffer) seguem para a fase 01.

## Caixas-pretas

Nenhuma no caminho atual.

**Contagem:** S1 0 · S2 0 · S3 2 em aberto (RT-02, RT-03), de natureza de contrato.
