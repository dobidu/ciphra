---
name: rt-safety-reviewer
description: Audita código de audio thread (processBlock, process, clap_plugin.process, renderBlock e tudo que eles chamam) contra o checklist 20-checklist-real-time-safety.md, produzindo um relatório RT-xx com local, severidade, fonte da regra e correção proposta. Use quando o usuário pedir revisão de real-time safety, "isto pode glitchar?", auditoria de threads, ou antes de qualquer release; também ao revisar bibliotecas de terceiros usadas no caminho de áudio.
---

# rt-safety-reviewer

## Entradas
- Código (arquivos ou repositório) e qual função é o ponto de entrada da audio thread.
- Formato(s) alvo (VST3, AU, CLAP, LV2) — os contratos diferem (`20` seção B).
- Framework e versão (JUCE 9? CLAP 1.2.x?).

## Procedimento
1. **Mapear o call graph** a partir do ponto de entrada: liste toda função alcançável, incluindo bibliotecas (JUCE `dsp::`, STL, libs de ML). Marque as que não têm fonte disponível como "caixa-preta — verificar documentação".
2. **Seção A (proibições)**: para cada função do grafo, procure alocação (`new`, `make_*`, containers que crescem, `std::string`, `String`, `std::function` com captura, `shared_ptr` copiado/destruído), locks (`lock`, `CriticalSection`, `ScopedLock`, `MessageManagerLock`, `try_lock` de `std::mutex`), espera ativa, I/O (`DBG`, `Logger`, `File`, `std::cout`, rede), exceções, chamadas de SO, mensagens ao controller (VST3).
3. **Seção B (contratos)**: verifique `numSamples == 0` e buffers nulos; in-place (entrada == saída); barramentos inativos; tamanho de bloco variável; parâmetros via filas sample-accurate; CLAP thread-check (sem `thread_local`); `setProcessing`/`reset` leve.
4. **Seção C (comunicação)**: cada dado compartilhado com UI/outras threads tem mecanismo lock-free (atomic lock-free confirmado, FIFO SPSC com política de transbordo, troca de ponteiro imutável com liberação fora da RT)? Spinlock, se houver, segue o padrão `try_lock` + fallback na RT e back-off na outra thread?
5. **Seção D (numérico)**: FTZ/DAZ por thread e restaurado; IIR/reverb sem risco de denormais; sem `memset`/reinicialização grande no callback; sem `std::map`/`unordered_map` no caminho quente.
6. **Testes recomendados** (`17` §4): contador de alocações, RADSan, teste de flush/in-place, teste de FTZ.

## Formato do relatório
```
RT-01 [S1] src/Voice.cpp:142 — std::vector<float>::push_back em process()
  Regra: 20 §A1 (Bencina 2011 "Memory allocation"; VST3 threading model)
  Correção: pré-alocar em prepare(); usar índice de escrita.
```
Severidades: S1 glitch provável; S2 glitch raro/degradação; S3 violação de contrato sem efeito imediato.
Termine com: contagem por severidade, lista de "caixas-pretas" não auditadas, e veredito (aprovado / aprovado com S3 / reprovado).

## Regras
- Não aprove por ausência de evidência: função sem fonte = pendência explícita.
- Cite a regra pelo número do `20` e pela fonte primária; não diga apenas "não é boa prática".
- Sugestões de correção devem ser concretas (padrão + onde no código), não genéricas.
