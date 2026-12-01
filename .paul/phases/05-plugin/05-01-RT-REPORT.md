# Revisão RT — adaptador do plugin (plano 05-01)

Skill: `rt-safety-reviewer` (checklist base 20, seções A–D). Data: 2026-12-01.
- **Ponto de entrada:** `CIPHRAProcessor::processBlock` (VST3, AU e Standalone, com JUCE 9.0.5).
- **Escopo:** o código novo do adaptador (`src/plugin/`).
- **Núcleo e FUNDIÇÃO:** já auditados nas revisões das fases 01–04 (`04-05-RT-REPORT.md`, aprovado com S3). Aqui só se confere como o adaptador cumpre os contratos que aquelas revisões deixaram abertos.

## Call graph alcançável de `processBlock`

| Função | Origem | Auditada |
|---|---|---|
| `juce::ScopedNoDenormals` | JUCE | ✓ (só registrador MXCSR/FPCR) |
| `getPlayHead()->getPosition()` | host/wrapper | **caixa-preta**: implementação do host; o wrapper VST3 monta a partir do `ProcessContext` (sem alocação visível no wrapper; o host não é auditável) |
| `Ponte::aplicar` | src/plugin | ✓ 42 `atomic<float>::load`, `std::pow`, cópias triviais, setters do núcleo, `Fundicao::pedir*`/`bombear` |
| `Agendador::process`, `PoolVozes::process`, `Escrita::process` | src/core | ✓ revisões 01-02, 03-03, 04-05 |
| `Fundicao::pedirMolde`/`pedirImagem`/`bombear` | src/fundicao | ✓ 04-05 (FIFO SPSC coalescer) |
| Iteração do `MidiBuffer` (`MidiBufferIterator`) | JUCE | ✓ só ponteiros |
| `MidiBuffer::addEvent(const void*, int, int)` | JUCE | ✓ FONTES S2: não realoca dentro da capacidade |
| `AudioBuffer::clear`, `getWritePointer`, `applyGainRamp` | JUCE | ✓ laços sobre o buffer; sem alocação |

## Achados

```
RT-18 [S3] src/plugin/CIPHRAProcessor.h:115 — `preparado_` era bool comum, escrito em prepare/release e lido no processBlock
  Regra: 20 §C1 (dado compartilhado entre threads só por atômico lock-free)
  Correção (aplicada): std::atomic<bool> com release/acquire. FECHADO.

RT-19 [S3] src/plugin/CIPHRAProcessor.cpp:190 — sem prepare, ou com bloco > maxBlock, o processBlock retornava sem escrever
  no buffer (o host recebia o conteúdo anterior do buffer)
  Regra: 20 §B5 (blocos de tamanho variável; o contrato pede ≤ maxBlock, mas a saída nunca pode ser lixo)
  Correção (aplicada): buffer.clear() antes de retornar. Teste "AC-3 (RT-19)". FECHADO.

RT-20 [S3] src/plugin/CIPHRAProcessor.cpp (bypass) — note-offs pendentes (golpe na última amostra do bloco) não saem
  enquanto o plugin está em bypass; saem quando o bypass desliga
  Regra: 20 §B (estado consistente em bypass); sem efeito de áudio; nota de percussão "one-shot" presa até sair do bypass
  Correção proposta: no ramo de bypass e em processBlockBypassed, esvaziar offsPendentes_ na amostra 0. ABERTO → 05-02.

RT-21 [S3] Standalone — o AudioProcessorPlayer do JUCE não faz ensureSize no MidiBuffer (os wrappers VST3/AU/AUv3/AAX
  fazem ensureSize(2048), FONTES S2); no Standalone, addEvent pode realocar nos primeiros blocos com MIDI out
  Regra: 20 §A1
  Correção proposta: no Standalone, desligar o MIDI out ou documentar (o Standalone é ferramenta de conferência, não de
  produção). ABERTO → fase 06 (decisão junto dos validadores).

RT-22 [S3] src/plugin/CIPHRAProcessor.cpp (prepareToPlay) — a ponte também roda em prepareToPlay, na message thread:
  o produtor das FIFO SPSC da FUNDIÇÃO muda de thread entre prepare e process
  Regra: 20 §C2 (SPSC = um produtor). Seguro pelo contrato do host: prepare e process nunca rodam juntos, e a FUNDIÇÃO
  é reiniciada (join + nova thread) dentro do prepare, o que dá happens-before. Documentado; sem mudança.
```

## Contratos abertos das revisões anteriores

| ID | Contrato | Estado |
|---|---|---|
| RT-02 | `TriploBuffer::prepare` antes de qualquer leitura | **fechado**: `prepareToPlay` para a FUNDIÇÃO, prepara os 3 triplos buffers e só depois liga os leitores e reinicia a FUNDIÇÃO |
| RT-05 | Note-ons > 64/bloco sem contador | **fechado**: até 128 por bloco, excesso em `notasDescartadas()` |
| RT-06 | `Agendador::setParametros`/`ligarMoldes` só no audio thread/prepare | **fechado**: setParametros só na Ponte (audio thread ou prepare); ligarMoldes só no prepare |
| RT-07 | Setters da TINTA no audio thread | **fechado** (Ponte) |
| RT-08 | Troca de CHAVE: fade de 50 ms e salto de fase | aberto → 05-02 |
| RT-10 | Estado subnormal no 1 polo: FTZ no adaptador | **fechado**: `ScopedNoDenormals` no início do bloco |
| RT-13 | `PoolVozes::setParametros`/`ligarAmostras` no audio thread | **fechado**: setParametros na Ponte; ligarAmostras só no prepare |
| RT-14 | `setColunasPorS`/`setBanda` no audio thread | **fechado**: Ponte, só quando mudam; recusa conta e tenta de novo no bloco seguinte |
| RT-15 | Troca de linhas/fases/B/δ zera BP e LP: fade de 50 ms | aberto → 05-02 |
| RT-16 | Setters da `tinta::Escrita` no audio thread | **fechado** (Ponte) |
| RT-17 | `pedir*`/`bombear` com produtor único; `bombear()` uma vez por bloco | **fechado**: Ponte, uma vez por bloco (ver RT-22) |

## Comunicação entre threads (seção C)

| Dado | Mecanismo | Estado |
|---|---|---|
| Parâmetros | `std::atomic<float>` do APVTS (`static_assert(is_always_lock_free)` na Ponte) | ✓ |
| Molde, ImageTable, Amostra | triplo buffer; a FUNDIÇÃO é o único escritor | ✓ |
| Fontes de imagem e amostra (estado) | `mutexFontes_`, só entre threads não RT (message thread, `setStateInformation`); o audio thread nunca toca | ✓ |
| Contadores (descartes, limitações, recusas) | `std::atomic<uint64_t>` relaxed | ✓ |
| `preparado_` | `std::atomic<bool>` (RT-18) | ✓ |

## Evidência

- **Alocação:** `test_plugin_process` "nenhuma alocação em processBlock…" dá 0 em 4 modos × voz on/off, com troca de parâmetros F, G e SB e superfície Caos, mais o teste de MIDI out cheio. Guarda `rt_alloc_guard.h`, build normal.
- **Contratos B3/B4/B5:** testes AC-3 (0 amostras, 0 canais, sem prepare, bloco > maxBlock, playhead vazio, parcial ou em loop).
- **TSan:** ver o APPLY-LOG (`build-tsan-plugin`).

## Contagem e veredito

| Severidade | Abertos | Fechados neste plano |
|---|---|---|
| S1 | 0 | 0 |
| S2 | 0 | 0 |
| S3 | 3 (RT-20, RT-21, RT-22 documentado) + RT-08/RT-15 herdados | 2 (RT-18, RT-19) + 9 herdados (RT-02, 05, 06, 07, 10, 13, 14, 16, 17) |

**Caixas-pretas não auditadas:** a implementação de `getPosition()` de cada host.

**Veredito: aprovado com S3** (AC-RT3).
