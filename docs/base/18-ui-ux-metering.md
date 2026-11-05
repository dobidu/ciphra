# 18 — UI/UX de plugins e metering (área I)

**Escopo.** Renderização (JUCE Graphics, OpenGL/Metal, WebView), HiDPI, acessibilidade, visualização (osciloscópio, espectro) e metering conforme normas (ITU-R BS.1770-5, EBU R 128 v5 e Tech 3341/3342), mais a interface UI↔audio thread.

**Data de verificação.** 2026-11-04. As normas foram verificadas na fonte primária (ITU e EBU); a parte de renderização JUCE está parcialmente verificada (documentação de `WebBrowserComponent`); OpenGL/Metal e acessibilidade ficam [pendente].

**Convenções.** `[fato]` com fonte; `[recomendação]` opinião minha com justificativa; `[pendente]` não verificado.

**Lista de fontes.**
- I1. ITU-R, Recommendation BS.1770-5 (11/2023), "Algorithms to measure audio programme loudness and true-peak audio level", aprovada em 2023-11-22, status "In force": https://www.itu.int/rec/R-REC-BS.1770-5-202311-I (página de registro, sumário e PDF lidos em 2026-11-04). Acesso: **aberta** (download gratuito). Estrutura: Annex 1 (algoritmo de loudness multicanal: pré-filtro K, soma ponderada, gating), Annex 2 (medição de true-peak), Annexes 3–4 (configurações com mais canais). Observação: há documento de trabalho da WP6C (2024-10 e 2025-09) para uma futura revisão BS.1770-6 — ainda não publicada em 2026-11-04.
- I2. EBU, Recommendation R 128 "Loudness normalisation and permitted maximum level of audio signals", **versão 5.0, novembro de 2023**: https://tech.ebu.ch/publications/r128 (página e PDF lidos em 2026-11-04). Acesso: **aberta**. Histórico: v4 (ago/2020) atualizou tolerâncias; v5 adicionou referências a R 128 s3, s4 e Tech 3401.
- I3. EBU Tech 3341 "Loudness Metering: 'EBU Mode' metering to supplement loudness normalisation in accordance with EBU R 128" (referenciado em I2 como [4]; **[pendente]** versão e leitura). Acesso: aberta.
- I4. EBU Tech 3342 "Loudness Range: a measure to supplement EBU R 128 loudness normalisation", revisão de novembro de 2023: https://tech.ebu.ch/docs/tech/tech3342.pdf (histórico e §2–3 lidos em 2026-11-04). Acesso: aberta. Histórico: v2 (ago/2011) mudou o gate relativo de −8 para −10 LU.
- I5. EBU R 128 s1 (short-form), s2 (streaming, v3 nov/2023), s3 (rádio, v2 nov/2023), s4 (conteúdo cinematográfico, nov/2023), Tech 3343 (guia de produção), Tech 3344 (distribuição), Tech 3401 (rádio): índice em https://tech.ebu.ch/loudness (lido em 2026-11-04). Acesso: aberta.
- I6. JUCE, `juce::WebBrowserComponent` e `WebBrowserComponent::Options` (docs.juce.com, branch master/develop): https://docs.juce.com/master/classWebBrowserComponent.html (lido em 2026-11-04). Acesso: aberta.
- I7. JUCE 9.0.x release notes (ver `21`, S1): novo parser SVG, fontes variáveis, OpenGL ES no Linux, janelas-filhas nativas (9.0.5).
- I8. JUCE accessibility (`juce::AccessibilityHandler`, `AccessibilityRole`), OpenGL (`juce::OpenGLContext`), `Desktop::getDisplays()` / `Component::getApproximateScaleFactorForComponent` para HiDPI: **[pendente]** leitura da documentação.
- R1/R6 (`20`) para a interface UI↔audio.

---

## 1. Metering conforme norma

### 1.1 Loudness (BS.1770-5, Annex 1)
`[fato]` O algoritmo: cada canal passa por um pré-filtro "K" em dois estágios (shelving de 1.ª ordem que modela a cabeça + passa-altas RLB), calcula-se a potência média z_i no intervalo T, soma-se com pesos por canal (surround ponderado; LFE excluído) e converte-se para LKFS = −0,691 + 10 log10 Σ G_i z_i; o loudness integrado usa **gating** em blocos de 400 ms com sobreposição de 75 %, gate absoluto de −70 LKFS e gate relativo de −10 LU abaixo da média gated-absoluta (I1, Annex 1, §§1–2 e figuras 1–2; os coeficientes do filtro são dados para 48 kHz e "o desempenho não é sensível a pequenas variações" — I1, nota ao Annex 1). `[fato]` A versão 5 trata ainda configurações com mais canais (Annexes 3–4) e remete ao Report BS.2217 para material de teste de conformidade (I1, "recommends" e nota 2).

`[fato]` LUFS (EBU) ≡ LKFS (ITU) (I2, nota 1).

`[recomendação]` Implementação em plugin: os coeficientes K são publicados para 48 kHz; para outras taxas, **redesenhar** o shelving e o passa-altas por transformação bilinear a partir das especificações analógicas (ou refatorar os coeficientes conforme a literatura de implementação do libebur128), e validar contra o material de teste de Tech 3341/BS.2217. Nunca reutilizar os coeficientes de 48 kHz em 44,1 kHz.

### 1.2 True-peak (BS.1770-5, Annex 2)
`[fato]` A medição de true-peak existe porque o pico real pode ocorrer **entre amostras**; o método do Annex 2 usa oversampling (4× para 48 kHz) com filtro de interpolação e detecção de pico sobre o sinal reamostrado, reportado em dBTP (I1, considerando (b), "recommends 5" e Annex 2 §§1–2).

`[recomendação]` Para o limiter de `11` §2.2: medir true-peak no mesmo caminho oversampleado que o detector; reportar a latência do filtro de interpolação.

### 1.3 EBU R 128 e "EBU Mode" (metering)
`[fato]` R 128 v5 recomenda loudness de programa de −23 LUFS, usa os descritores Loudness Range (LRA, Tech 3342) e Maximum True Peak Level, e exige medidor compatível com BS.1770 (incluindo o gating da equação (7)) e com Tech 3341 (I2, "recommends" k; e a lista de descritores). `[fato]` Tech 3342 define LRA por um esquema de gating em cascata (absoluto em −70 LUFS, relativo em −20 LU) sobre a distribuição de loudness de curto termo, tomando o intervalo entre os percentis 10 % e 95 % (I4, §§2–3 e figura ilustrativa "The Matrix"). `[fato]` Momentary (400 ms) e Short-term (3 s) não são gated; Integrated é gated (I2 e I3; detalhe de I3 **[pendente]**).

`[recomendação]` Um medidor "EBU Mode" em plugin deve expor M, S, I, LRA e TP com as escalas EBU +9 e +18, e passar nos sinais de teste de Tech 3341 — isto é verificável e vira um teste automatizado (`17` §2).

## 2. Renderização

### 2.1 JUCE Graphics (software) e OpenGL
`[fato]` JUCE 9 trouxe novo parser SVG e fontes variáveis (9.0.0) e janelas-filhas nativas (9.0.5) (I7). **[pendente]** documentação de `OpenGLContext::attachTo` e de renderização por `CachedComponentImage`; comparação de custo CPU entre software e OpenGL para medidores a 60 fps. `[recomendação]` Para medidores e analisadores: repintar só a região suja (`repaint(area)`), usar `Timer` a 30–60 Hz lendo dados de um buffer atômico (ver §4), e nunca bloquear a message thread esperando a audio thread.

### 2.2 WebView
`[fato]` `WebBrowserComponent` suporta backends WebView2 (Chromium/Edge) no Windows (`JUCE_USE_WIN_WEBVIEW2` e opção `NEEDS_WEBVIEW2` no CMake) com fallback para IE, e WKWebView em sistemas Apple; `Options::withNativeIntegrationEnabled` injeta `window.__JUCE__.backend` para eventos e funções nativas registradas com `withNativeFunction` (callback sempre na message thread); `withResourceProvider` serve recursos locais sem rede; `evaluateJavascript` executa scripts; a documentação alerta que integrações nativas só devem ser habilitadas com controle total do conteúdo carregado (I6). `[fato]` Existe um módulo JavaScript "JUCE frontend helper" (`import { getNativeFunction } from "./juce"`) e receptores como `WebControlParameterIndexReceiver` para ligar controles web a parâmetros (I6).

`[recomendação]` WebView para UIs ricas (AutoRemix, BAQUE) quando a equipe tiver front-end em JS; custo: memória e tempo de abertura maiores, e dependência do runtime WebView2 no Windows. Para Grano e plugins de DSP simples, `juce::Graphics` basta. Em qualquer caso, a ponte UI↔processor passa por `AudioProcessorValueTreeState` ou parâmetros, nunca por chamadas diretas ao DSP.

### 2.3 HiDPI
**[pendente]** `Desktop::getDisplays()`, `Displays::Display::scale`, `Component::getApproximateScaleFactorForComponent` e o comportamento em hosts que escalam a janela do plugin (Windows per-monitor DPI). `[recomendação]` desenhar em coordenadas lógicas, usar SVG/vetores (parser novo do JUCE 9), e testar em 100/150/200 % em cada host.

## 3. Acessibilidade
**[pendente]** `juce::AccessibilityHandler`, `setTitle`/`setDescription`/`setHelpText`, `AccessibilityRole`, navegação por teclado em plugins (hosts capturam teclado) — ler docs e o tutorial oficial. `[recomendação]` Todo controle expõe nome, valor em texto (com unidade) e incrementos por teclado; verificar com VoiceOver e NVDA. Referência adicional **[pendente]**: trabalhos sobre acessibilidade de DAWs/plugins (p.ex. Payne et al., NIME/CHI).

## 4. Interface UI ↔ audio thread (visualização)
- `[fato]` A audio thread não pode esperar a UI nem alocar (R1); a UI lê dados por estruturas sem lock (`20` C6).
- `[recomendação]` **Medidores**: a audio thread escreve pico e RMS por bloco em `std::atomic<float>` (ou um array fixo de atômicos por canal); a UI lê a 30–60 Hz e aplica balística de queda na própria UI.
- `[recomendação]` **Osciloscópio/espectro**: FIFO SPSC de blocos de amostras (`20` C2) com política de descarte quando cheia; a FFT roda na message thread ou numa thread de fundo, nunca na audio thread.
- `[recomendação]` **Loudness**: o integrador gated precisa de histórico de 400 ms com hop de 100 ms — manter o buffer de blocos na audio thread (pré-alocado) e publicar M/S por atômico; I e LRA computados fora da audio thread a partir dos valores de bloco enfileirados.

## 5. Lacunas (vão para `99`)
- Ler Tech 3341 (sinais de teste e EBU Mode) e registrar versão.
- Documentação JUCE: OpenGL, HiDPI, acessibilidade; medir custo de renderização.
- Verificar coeficientes K para taxas ≠ 48 kHz (abordagem do libebur128 e sua licença MIT — **[pendente]** confirmar).
