# 20 — Checklist de real-time safety para a audio thread

**Escopo.** Lista acionável para revisar `processBlock` / `process()` / `clap_plugin.process` e tudo que é chamado a partir deles. Serve de base para a skill `rt-safety-reviewer`. Cada item traz: o que verificar, por que (com fonte), como detectar e como corrigir.

**Data de verificação.** 2026-11-04.

**Convenções.** `[fato]` com fonte; `[recomendação]` opinião minha com justificativa; `[pendente]` não verificado na fonte primária.

**Lista de fontes.**
- R1. Ross Bencina, "Real-time audio programming 101: time waits for nothing", 2011 (rev. 2011-08-13): http://www.rossbencina.com/code/real-time-audio-programming-101-time-waits-for-nothing (lido na íntegra em 2026-11-04). Acesso: aberta. Seções citadas pelo título.
- R2. Steinberg, VST 3 Developer Portal, "VST 3 API Documentation", seção "VST 3 threading model" e subseção "IAudioProcessor" (itens 3–4): https://steinbergmedia.github.io/vst3_dev_portal/pages/Technical+Documentation/API+Documentation/Index.html (lido em 2026-11-04). Acesso: aberta.
- R3. Steinberg, VST 3 Developer Portal, "Audio Processor Call Sequence" (diagrama de estados e aviso sobre `setProcessing`): https://steinbergmedia.github.io/vst3_dev_portal/pages/Technical+Documentation/Workflow+Diagrams/Audio+Processor+Call+Sequence.html (lido em 2026-11-04). Acesso: aberta.
- R4. Steinberg, referência `Vst::IAudioProcessor` (VST 3.8), notas de thread por método: https://steinbergmedia.github.io/vst3_doc/vstinterfaces/classSteinberg_1_1Vst_1_1IAudioProcessor.html (lido em 2026-11-04). Acesso: aberta.
- R5. CLAP, `include/clap/ext/thread-check.h`, comentário `@page thread-check` (definição de main-thread e audio-thread): https://github.com/free-audio/clap/blob/main/include/clap/ext/thread-check.h (lido em 2026-11-04 via cópia empacotada no Debian; texto idêntico). Acesso: aberta.
- R6. Timur Doumler, "Using locks in real-time audio processing, safely", timur.audio, 2020: https://timur.audio/using-locks-in-real-time-audio-processing-safely (lido na íntegra em 2026-11-04). Acesso: aberta. Seções citadas pelo título.
- R7. Dave Rowland & Fabian Renn-Giles, "Real-time 101" (partes I e II), ADC 2019; materiais em https://github.com/drowaudio/presentations (vídeos: https://youtu.be/Q0vrQFyAdWI e https://www.youtube.com/watch?v=PoZAo2Vikbo). Acesso: aberta. **Não assisti nesta rodada**; uso apenas como apontador, sem atribuir afirmações específicas.
- R8. Fórum JUCE, "State of the Art Denormal Prevention" (origem de `juce::ScopedNoDenormals`; inclui o trecho de implementação com máscara MXCSR `0x8040` e bit FZ (1<<24) em ARM; e a observação de que cada thread precisa setar os flags separadamente): https://forum.juce.com/t/state-of-the-art-denormal-prevention/16802 (lido em 2026-11-04). Acesso: aberta. Fonte secundária; a primária é `modules/juce_audio_basics/buffers/juce_FloatVectorOperations.h/.cpp`.
- R9. Dave Rowland, "Lock-free Queues in the Multiverse of Madness", ADC 2025 (slides PDF): https://drowaudio.github.io/presentations/ADC%202025%20-%20Lock-free%20queues%20in%20the%20multiverse%20of%20madness/Lock-free%20queues%20in%20the%20multiverse%20of%20madness.pdf (apenas as primeiras páginas lidas em 2026-11-04). Acesso: aberta.

---

## Como usar
1. Rode a seção A (proibições absolutas) em todo arquivo que a audio thread toca, inclusive bibliotecas.
2. Rode a seção B (contratos do formato) uma vez por formato alvo.
3. Rode a seção C (comunicação entre threads) para cada ponto de compartilhamento de dado.
4. Rode a seção D (numérico) para cada módulo DSP.
5. Registre cada violação como `RT-xx` com local, severidade e correção proposta.

Severidade: **S1** = glitch provável sob carga (bloqueio, alocação, I/O); **S2** = glitch raro ou degradação (algoritmo com pior caso ruim, denormais); **S3** = violação de contrato de formato sem efeito imediato (ex.: chamar host fora da UI thread).

---

## A. Proibições absolutas na audio thread

| # | Verificar | Por quê | Detectar | Corrigir |
|---|---|---|---|---|
| A1 | Nenhum `new`/`delete`/`malloc`/`free`, nem containers que crescem (`std::vector::push_back`, `std::string`, `std::map`), nem `std::function` com captura grande, nem `std::shared_ptr` criado/destruído | `[fato]` Alocadores podem usar locks, pedir memória ao SO (inclusive paginar para disco) e usar algoritmos de tempo imprevisível (R1, seção "Memory allocation"). `[fato]` VST3 exige "avoid any memory allocation" em `process` e `setProcessing` (R2, "VST 3 threading model"); CLAP lista `malloc()`/`free()` entre as operações a evitar (R5). | Grep por `new`, `make_shared`, `make_unique`, `push_back`, `emplace`, `resize`, `reserve`, `std::string`, `String` dentro do call graph de `process`; sanitizers com hook de malloc em teste (ver skill `plugin-test-harness`) | Pré-alocar em `prepareToPlay`/`setupProcessing`/`activate`; pools de objetos; alocador determinístico só da audio thread (R1 cita SuperCollider usando o algoritmo de Doug Lea) |
| A2 | Nenhum `std::mutex::lock`, `lock_guard`, `scoped_lock`, `juce::CriticalSection`, e **nem `try_lock` de `std::mutex`** | `[fato]` Três razões contra locks: inversão de prioridade, tempo não limitado da seção crítica, e dependência do escalonador (R1, seções "#1", "#2", "#3 reason to not use locks"). `[fato]` `std::mutex::try_lock` é seguro, mas o `unlock()` subsequente (escondido no RAII) pode fazer syscall para acordar outra thread (R6, "Don't use std::mutex::try_lock!"). | Grep por `lock`, `CriticalSection`, `ScopedLock`, `MessageManagerLock` | Atômicos, FIFO SPSC, estruturas imutáveis trocadas por ponteiro atômico (R6, "Summary"); se lock for inevitável, spinlock com `try_lock` na audio thread e fallback (R6, "What about spinlocks?") |
| A3 | Nenhum spin-wait na audio thread | `[fato]` Um "spin lock" caseiro que espera outra thread sofre a mesma inversão de prioridade (R1, "#1 reason"). `[fato]` A audio thread só deve chamar `try_lock()` e cair num fallback; o loop de espera fica na outra thread (R6, "Summary"). CLAP: "spin mutexes are worse" (R5). | Procurar `while (!flag...)` | `try_lock` + fallback (bypass, último valor, fade) |
| A4 | Nenhum I/O: arquivo, rede, console, `printf`, `DBG`, `NSLog`, `std::cout`, GUI | `[fato]` I/O em disco espera o cabeçote (~8 ms em discos de consumo) além de locks e alocação internos; inclui `printf`/`NSLog`/APIs de GUI (R1, "Waiting for hardware…" e "In summary"). CLAP lista "I/O, waiting" (R5). | Grep por `DBG`, `Logger`, `File`, `std::cout`, `fopen`, `URL` | Enfileirar mensagens de log em FIFO e drenar na UI/background thread |
| A5 | Nenhuma chamada de SO ou de biblioteca que não garanta comportamento real-time | `[fato]` "If you don't know how long it will take, don't do it"; assumir que toda API do sistema pode alocar, travar ou ter pior caso ruim (R1, "Sources of glitches" e "Combinations of all of the above"). | Revisar cada símbolo externo chamado | Pré-computar fora da audio thread; substituir por implementação própria |
| A6 | Nenhuma exceção lançada/capturada, nenhum RTTI caro, nenhum `dynamic_cast` em loop | `[recomendação]` Exceções envolvem alocação e desenrolamento de tempo imprevisível; mesma lógica de A5. | Compilar com `-fno-exceptions` o módulo DSP quando possível | `noexcept` em todo o caminho quente |
| A7 | Nenhum `std::shared_ptr` destruído na audio thread (último owner) | `[recomendação]` Decrementar o contador pode disparar `delete` → viola A1. R6 ("The correct answer…") recomenda estruturas imutáveis com troca de versão; a destruição da versão antiga deve ocorrer na thread não-RT. | Procurar `shared_ptr` lidos/copiados em `process` | Padrão "garbage collector" na thread de mensagens (R6, intro); RCU (ver `16`) |
| A8 | Nenhuma mensagem para o controller durante o `process` (VST3) | `[fato]` "messages from the processor to the controller must not be sent during the process call" (R2, "Private communication"). | Grep por `sendMessage`, `IMessage` dentro de `process` | Usar `outputParameterChanges` para parâmetros ou a extensão Data Exchange (R2) |

## B. Contratos do formato

| # | Verificar | Fonte |
|---|---|---|
| B1 | VST3: só `process` e `setProcessing` podem vir da audio thread; **todo o resto** (incl. `setState`, `getState`, `setupProcessing`, `setBusArrangements`) vem da UI thread; e **todas** as funções do host são chamadas pelo plugin na UI thread | `[fato]` R2, "VST 3 threading model" (três regras). R4 anota por método: `process` = `[processing-thread & Processing]`; `setProcessing` = `[(UI-thread or processing-thread) & Activated]`; `setupProcessing` = `[UI-thread & (Initialized \| Connected)]`. |
| B2 | VST3: `setProcessing(true)` deve resetar estado interno (limpar delays) e ser leve, sem alocação | `[fato]` R3, aviso sobre `setProcessing`; R2, "IAudioProcessor", item 3. |
| B3 | VST3: `process` pode ser chamado com `numSamples == 0` e sem buffers, apenas para flush de parâmetros | `[fato]` R2, "IAudioProcessor", item 4, "Important". Código que assume `numSamples > 0` ou desreferencia buffers quebra. |
| B4 | VST3: ponteiros de buffer de entrada e saída podem ser **os mesmos** (in-place) e múltiplas saídas podem compartilhar buffer | `[fato]` R2, "IAudioProcessor", item 4, "Note". Não zerar a saída antes de ler a entrada. |
| B5 | VST3: o host deve fornecer buffers para **todos** os barramentos, inclusive inativos; o ponteiro de dados pode ser nulo | `[fato]` R2, mesmo item. Checar nulo antes de acessar. |
| B6 | VST3: `numSamples` varia de chamada em chamada entre 1 e `maxSamplesPerBlock` | `[fato]` R2, "Block Size". Não assumir blocos de tamanho fixo nem potência de 2. |
| B7 | VST3: mudanças de parâmetro chegam via `IParameterChanges`/`IParamValueQueue` com posição em samples; automação e GUI chegam pelo mesmo caminho | `[fato]` R2, "Parameters & Automation". Base para automação sample-accurate (ver `16`). |
| B8 | CLAP: funções `[audio-thread]` **não são concorrentes** entre si para a mesma instância, mas a audio-thread é simbólica — o host pode usar threads de SO diferentes ao longo do tempo (thread pool) | `[fato]` R5, `@page thread-check`. Consequência: não usar `thread_local` nem identidade de thread do SO para detectar a audio thread; usar `clap_host_thread_check`. |
| B9 | CLAP: deadline pode ser < 1 ms | `[fato]` R5. |
| B10 | JUCE: `processBlock` pode ser chamado de qualquer thread de áudio do host e concorrente com chamadas da message thread a outros métodos | **[pendente]** reler a documentação de `juce::AudioProcessor::processBlock` e `prepareToPlay` em docs.juce.com antes de citar o texto. |

## C. Comunicação entre threads

| # | Verificar | Fonte / justificativa |
|---|---|---|
| C1 | Valor numérico simples compartilhado → `std::atomic<T>` com `T` builtin, confirmado lock-free (`is_always_lock_free`) | `[fato]` R6, parágrafo "In the simplest case…". `[recomendação]` `static_assert(std::atomic<T>::is_always_lock_free)`. |
| C2 | Fluxo de objetos (MIDI, comandos) → FIFO SPSC lock-free, pré-alocada | `[fato]` R1, "Coda" (lock-free FIFO como melhor prática; `pa_ringbuffer` do PortAudio como base); R6 cita `boost::spsc_queue`. `[fato]` R9 (slides 7 em diante) distingue blocking / lock-free / wait-free: wait-free tem tempo limitado e sem laços ilimitados. |
| C3 | Estrutura grande (grafo, vetor de vozes, lista de samples) → imutável + troca por ponteiro atômico; a versão antiga é liberada fora da audio thread | `[fato]` R6, "The correct answer, in my opinion…". |
| C4 | Se houver lock inevitável: spinlock baseado em `atomic_flag`; audio thread só `try_lock` + fallback; a thread que espera usa back-off (spin → `_mm_pause` → yield único) | `[fato]` R6, seções "Exponential back-off", "Don't yield in a loop", "Don't sleep", "Implementation". |
| C5 | Toda FIFO tem política de transbordo definida (descartar, coalescer) e nunca bloqueia o produtor RT | `[recomendação]` Uma FIFO cheia que faz o produtor esperar vira um lock (viola A3). |
| C6 | Dado lido pela UI (meters, FFT) é escrito pela audio thread sem esperar o leitor | `[recomendação]` Double/triple buffer com índice atômico; nunca lock. |

## D. Numérico e algorítmico

| # | Verificar | Fonte / justificativa |
|---|---|---|
| D1 | FTZ/DAZ ativados **em cada thread** que processa áudio, no início do callback, e restaurados ao sair | `[fato]` R8: implementação de `ScopedNoDenormals` seta bits DAZ+FZ do MXCSR (`0x8040`) em x86 e FZ (bit 24 do FPSCR) em ARM; relato de que o flag setado só na thread principal não cobre threads auxiliares; e o alerta de que o Pro Tools reclama de plugins que alteram o modo e não restauram. |
| D2 | IIRs e reverbs: verificar convergência a zero sem denormais mesmo com FTZ desligado (hosts que não garantem) | `[fato]` R8 (página 2): IIRs "muito provavelmente" entram em faixa denormal; denormais são inúteis para sinal de áudio. `[recomendação]` adicionar DC/ruído de −200 dB só se não puder garantir FTZ. |
| D3 | Pior caso, não caso médio: nenhum `memset` grande, nenhuma reinicialização de delay longa dentro do callback | `[fato]` R1, "Poor worst-case complexity algorithms" (exemplo do `memset` em delay line; amortizar em vários callbacks). |
| D4 | Nenhum trabalho "em rajada" (recalcular tabelas, FFT de inicialização) no callback | `[fato]` R1, "In summary" ("Do amortize computation…"). |
| D5 | Memória da audio thread "quente" ou travada (`mlock`/`VirtualLock`) quando o conjunto de dados é grande | `[fato]` R1, "Invisible things: garbage collection, page faults". |
| D6 | Sem `std::map`, `std::unordered_map`, `std::list` no caminho quente | `[fato]` R1 avisa que métodos STL são otimizados para caso médio ("Poor worst-case…"); além disso alocam (A1). |

## E. Testes que automatizam este checklist
- `[recomendação]` Teste com hook de `malloc` que aborta se houver alocação durante `process` (contagem via `operator new` substituído em build de teste).
- `[recomendação]` Teste de thread-check: compilar o plugin como CLAP e rodar `clap-validator`, que exercita o contrato de threads (ver `21`, §5).
- `[recomendação]` Teste de flush: chamar `process` com `numSamples = 0` e buffers nulos (B3) e com in-place (B4).
- `[recomendação]` Teste de denormais: alimentar impulso e silêncio por 60 s e medir tempo por bloco (D2).
- Vídeos R7 (ADC19) cobrem custos medidos de mutex/condvar/atomics — **[pendente]** assistir e extrair números para a seção C.
