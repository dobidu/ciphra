# 21 — SDKs, frameworks, versões e licenças

**Escopo.** Formatos de plugin (VST3, AU/AUv3, AAX, CLAP, LV2), frameworks (JUCE, iPlug2, DPF, nih-plug, Faust, Cmajor, RNBO) e validadores, com versão corrente, licença e fonte primária. Inclui análise de compatibilidade com GPLv3 para os projetos BAQUE (GPLv3), Grano, AutoRemix e a pesquisa de clonagem (Faust como representação intermediária).

**Data de verificação.** 2026-11-04. Cada linha registra a data em que a fonte foi lida. Versões mudam com frequência; antes de fixar uma dependência em um projeto, reconfirme a linha correspondente.

**Convenções.** `[fato]` = afirmação com fonte verificada; `[recomendação]` = opinião minha, com justificativa; `[pendente]` = não verificado na fonte primária (listado também em `99-lacunas-e-pendencias.md`).

**Lista de fontes.**
- S1. JUCE — página de releases do repositório oficial: https://github.com/juce-framework/JUCE/releases (verificado em 2026-11-04). Acesso: aberta.
- S2. JUCE — `LICENSE.md` no branch master: https://github.com/juce-framework/JUCE/blob/master/LICENSE.md (verificado em 2026-11-04). Acesso: aberta.
- S3. JUCE — README do repositório (seção "Licensing"): https://github.com/juce-framework/JUCE (verificado em 2026-11-04). Acesso: aberta.
- S4. Steinberg — anúncio oficial "VST 3.8.0 SDK Released", fórum de desenvolvedores, autor Yvan Grabit (Steinberg), 2025-10-21: https://forums.steinberg.net/t/vst-3-8-0-sdk-released/1011988 (verificado em 2026-11-04). Acesso: aberta.
- S5. Steinberg — anúncio oficial "VST 3.8.1 SDK Released", 2026-08-11: https://forums.steinberg.net/t/vst-3-8-1-sdk-released/1038865 (verificado em 2026-11-04). Acesso: aberta.
- S6. Steinberg — press release "VST 3 Now Available Under MIT License", 2025-10-29 (PDF oficial): https://ocl-steinberg-live.steinberg.net/_storage/asset/819253/storage/master/Press%20Release%20-%202025-10-29%20-%20VST%203.8%20-%20EN.pdf (verificado em 2026-11-04). Acesso: aberta.
- S7. CLAP — repositório oficial free-audio/clap (README e arquivo LICENSE): https://github.com/free-audio/clap (verificado em 2026-11-04). Acesso: aberta.
- S8. CLAP — `ChangeLog.md` oficial: https://github.com/free-audio/clap/blob/main/ChangeLog.md (verificado em 2026-11-04). Acesso: aberta.
- S9. Avid — página do AAX SDK no portal de desenvolvedores: https://developer.avid.com/aax/ (verificado em 2026-11-04; o SDK em si fica atrás de aceite de licença). Acesso: institucional/click-through.
- S10. Fórum JUCE, tópico "AAX open source release", mensagens #17 (yfede, 2024-07-01, transcrevendo o cabeçalho de licença do AAX SDK 2.8.0) e #19 (t0m, equipe JUCE, 2024-07-02): https://forum.juce.com/t/aax-open-source-release/44017 (verificado em 2026-11-04). Acesso: aberta. **Fonte secundária**: o texto primário é o cabeçalho dos arquivos do AAX SDK ≥ 2.8.0.
- S11. JUCE — release 8.0.3 ("Updated the AAX SDK to 2.8.0") e 8.0.0 ("Bundled the AAX SDK"): https://github.com/juce-framework/JUCE/releases/tag/8.0.3 e https://github.com/juce-framework/JUCE/releases/tag/8.0.0 (verificado em 2026-11-04). Acesso: aberta.
- S12. Faust — página de releases do repositório oficial grame-cncm/faust: https://github.com/grame-cncm/faust/releases (verificado em 2026-11-04). Acesso: aberta.
- S13. Faust — arquivo `debian/copyright` do pacote Faust 2.79.3 (lista licença por arquivo): https://sources.debian.org/src/faust/2.79.3%2Bds-2/debian/copyright (verificado em 2026-11-04). Acesso: aberta. Fonte secundária, mas mantida por empacotadores que auditam arquivo a arquivo.
- S14. Cmajor — página oficial "Cmajor Licensing": https://cmajor.dev/docs/Licence (verificado em 2026-11-04). Acesso: aberta.
- S15. Cycling '74 — "Cycling '74 License for Max-Generated Code for Export": https://support.cycling74.com/hc/en-us/articles/10730031661587 (verificado em 2026-11-04). Acesso: aberta.
- S16. Cycling '74 — "RNBO Export Licensing FAQ": https://support.cycling74.com/hc/en-us/articles/10730637742483 (verificado em 2026-11-04). Acesso: aberta.
- S17. DPF — `LICENSING.md` oficial (tabela de licença por formato de destino): https://git.kx.studio/DISTRHO/DPF/src/commit/4100e47d4c13dc7e5fc6b087be442ac3c1237896/LICENSING.md e README em https://github.com/DISTRHO/DPF (verificado em 2026-11-04). Acesso: aberta.
- S18. iPlug2 — README oficial, parágrafo sobre licença, apontando para `LICENSE.txt`: https://github.com/iPlug2/iPlug2 (verificado em 2026-11-04 via espelho indexado; conferir o LICENSE.txt diretamente). Acesso: aberta.
- S19. LV2 — anúncio da versão 1.18.0 por David Robillard (linux-audio-announce, 2020-04-26): https://lists.linuxaudio.org/archives/linux-audio-announce/2020-April/002810.html; versão 1.18.10 confirmada apenas por metadados de distribuições (Fedora/EL10, licença ISC). Acesso: aberta. **[pendente]** confirmar em https://lv2plug.in.
- S20. FSF — GNU GPL v3, seção 13 ("Use with the GNU Affero General Public License"): https://www.gnu.org/licenses/gpl-3.0.html (texto estável; citado de conhecimento próprio do texto da licença, sem releitura nesta data). Acesso: aberta.
- S21. CLAP — Arch Linux, pacote `clap` 1.2.8, licença MIT (metadado de distribuição, usado só como confirmação cruzada): https://archlinux.org/packages/extra-testing/any/clap/ (verificado em 2026-11-04).

---

## 1. Tabela-resumo: formatos de plugin

| Formato | Versão corrente | Data da versão | Licença do SDK | Compatível com GPLv3? | Fonte | Verificado em |
|---|---|---|---|---|---|---|
| **VST3** | SDK 3.8.1 | 2026-08-11 | **MIT** (desde 3.8.0, 2025-10-20) | Sim (MIT é permissiva e compatível) | S4, S5, S6 | 2026-11-04 |
| **CLAP** | 1.2.10 (última entrada do ChangeLog) | — (ChangeLog não data entradas) | **MIT** | Sim | S7, S8, S21 | 2026-11-04 |
| **AAX** | SDK 2.8.x (versão exata atual: [pendente]) | 2.8.0 em meados de 2024 | Dual: licença Avid **ou GPLv3** (cabeçalho dos arquivos do SDK ≥ 2.8.0) | Sim pelo lado GPLv3 do dual; **mas** distribuição pública exige assinatura PACE/iLok e o Pro Tools comercial só carrega AAX assinados (ver §3.3) | S9, S10, S11 | 2026-11-04 |
| **AU / AUv3** | Framework do macOS/iOS (sem numeração própria de SDK) | — | Headers da Apple (termos do Xcode/SDK); `AudioUnitSDK` em github.com/apple: licença [pendente] | Plugins GPLv3 em AU existem e são comuns (p.ex. os construídos com JUCE/DPF); a exceção de "System Libraries" da GPLv3 (§1) cobre os headers do sistema. Análise jurídica própria: [pendente] | — | — |
| **LV2** | 1.18.10 (confirmado apenas por distros) | — | **ISC** | Sim | S19 | parcial |

### Notas por formato

**VST3.** `[fato]` A versão 3.8.0 (2025-10-20) tornou o VST 3 SDK código aberto sob MIT, substituindo o modelo dual anterior (proprietário ou GPLv3) (S4; S6, parágrafos 1–3). `[fato]` A 3.8.0 trouxe MIDI 2.0 via `IMidiLearn2` e `IMidiMapping2` (substituindo `IMidiLearn`/`IMidiMapping`) e suporte preliminar a Wayland no Linux (S4, lista "Interface changes"). `[fato]` A 3.8.1 (2026-08-11) acrescentou `ITransportControl`, IDs de Note Expression para controladores por nota do MIDI 2.0, perfil de articulação orquestral, o formato "Clipboard VST-XML" para troca de áudio/elementos musicais entre plugins e aplicações, e caminhos `/usr/lib64/vst3` e `/usr/local/lib64/vst3` no Linux (S5, lista de mudanças). `[fato]` Mudança de ABI pequena no `Midi2Controller` (`ivstmidimapping2.h`) na 3.8.1 exige adaptação de quem já usava a 3.8.0 (S5).

Consequência prática para BAQUE: `[fato]` o SDK pode ser redistribuído junto com o código-fonte GPLv3 (MIT permite), o que antes exigia o lado GPLv3 do dual e não permitia incluir o SDK em repositórios públicos sem cuidado.

**CLAP.** `[fato]` O repositório é licenciado sob MIT (S7, rodapé "License"). `[fato]` A última entrada do ChangeLog é 1.2.10, com a extensão draft `param-hovered` e esclarecimento de `CLAP_PARAM_IS_BYPASS`; a 1.2.9 introduziu extensões draft para operações em thread de fundo (`background-activation`, `background-state-context`, `background-progress`) e `flush-events` (S8, seções "Changes in 1.2.10" e "1.2.9"). `[fato]` A ABI é estável dentro da série 1.x: um plugin compilado com CLAP 1.x carrega em qualquer host 1.y (S7, README, seção "Learn about CLAP"). `[fato]` O ChangeLog da 1.2.0 documenta uma quebra de IDs de extensões ao estabilizar drafts, mitigada por IDs `*_COMPAT` (S8, "Changes in 1.2.0 › Notes regarding extension ID change").

**AAX.** `[fato]` O portal da Avid distribui o SDK mediante aceite de licença click-through (S9). `[fato]` A partir do AAX SDK 2.8.0, o cabeçalho de cada arquivo-fonte declara licenciamento comercial **ou** GPLv3 (S10, mensagem #17, transcrição do cabeçalho). `[fato]` A equipe JUCE confirmou que a cópia do AAX SDK embutida no JUCE também está sob GPLv3 (S10, mensagem #19), e o JUCE 8.0.0 passou a embutir o AAX SDK, atualizado para 2.8.0 no 8.0.3 (S11). **[pendente]** Ler o texto integral da licença Avid na página de download, pois o cabeçalho é um resumo.

**AU/AUv3.** Não houve verificação nesta rodada; a linha fica marcada [pendente] por inteiro, exceto a observação de que o VST3 SDK 3.7.12+ inclui wrappers AU/AUv3 que podem usar o `AudioUnitSDK` oficial da Apple (S5 confirma manutenção desses wrappers nas notas de 3.7.13).

**LV2.** `[fato]` A 1.18.0 foi anunciada por David Robillard em 2020-04-26 com a garantia de que nenhuma mudança quebra compatibilidade binária de plugins (S19). A versão 1.18.10 e a licença ISC vêm de metadados de distribuições; a página oficial não foi lida nesta rodada.

---

## 2. Tabela-resumo: frameworks e linguagens

| Framework | Versão corrente | Data | Licença | Compatível com GPLv3? | Fonte | Verificado em |
|---|---|---|---|---|---|---|
| **JUCE** | 9.0.5 | 2026-11-02 | Dual: **AGPLv3** ou licença comercial JUCE 9 | Sim, via GPLv3 §13 (ver §3.1) | S1, S2, S3 | 2026-11-04 |
| **iPlug2** | sem releases numerados (branch master) | — | "zlib-like" (LICENSE.txt) | Sim (permissiva) | S18 | 2026-11-04 (README); LICENSE.txt [pendente] |
| **DPF** | sem releases numerados | — | **ISC**; restrições por formato em LICENSING.md | Sim | S17 | 2026-11-04 |
| **nih-plug** (Rust) | sem releases numerados | — | ISC (README) | Sim | — | **[pendente]** ler LICENSE |
| **Faust** | 2.85.5 (última vista nos releases; pode haver mais recente) | 2026-03-20 | Compilador: GPL-2+; bibliotecas `.lib` e arquiteturas: majoritariamente LGPL-2.1+ "with FAUST exception" (varia por arquivo) | Sim para o código gerado (ver §3.4) | S12, S13 | 2026-11-04 |
| **Cmajor** | releases em github.com/cmajor-lang/cmajor (número [pendente]) | — | Dual: **GPLv3** ou comercial | Sim pelo lado GPLv3 | S14 | 2026-11-04 |
| **RNBO** (Cycling '74) | 1.x | — | Código exportado: dual (licença Cycling '74 para código exportado **ou GPLv3**); engine de suporte: MIT | Sim pelo lado GPLv3 | S15, S16 | 2026-11-04 |

### Notas por framework

**JUCE.** `[fato]` 9.0.5 é a versão marcada "Latest", publicada em 2026-11-02; a série 9.x começou em 2026-07-21 (9.0.0: novo parser SVG, fontes variáveis, nova implementação CoreAudio, OpenGL ES no Linux). A 9.0.3 adicionou leitura/escrita de Opus e WebP; a 9.0.4, API de desconexão de dispositivos MIDI; a 9.0.5, janelas-filhas nativas, proteção contra ZIP/XML/JSON/PNG/GIF/WAV/AIFF malformados e HarfBuzz 15 (S1). `[fato]` Paralelamente existem releases de segurança para as séries antigas (8.0.17-security e 7.0.14-security, ambas 2026-11-02) corrigindo parsing de WAV/AIFF, ZipFile, XML, GIF, PNG, OSC, JSON e ValueTree (S1). `[fato]` Os módulos JUCE são dual-licenciados sob **AGPLv3** e a licença comercial "JUCE 9 EULA"; os exemplos são ISC; o inventário de dependências de terceiros está em `JUCE.spdx.json` (S2). `[fato]` O README instrui assistentes de IA a ler o LICENSE.md e informar que uma licença comercial pode ser necessária (S3) — registro aqui para cumprir essa instrução: **se qualquer plugin deste projeto for distribuído sem código-fonte sob AGPLv3, será necessária licença comercial JUCE.**

`[recomendação]` Para projetos novos, fixar JUCE ≥ 9.0.5 e não a série 8.x: a 9.x já recebeu cinco patches e a Apple exige Xcode 27/iOS 26 (9.0.5 cita compatibilidade com ambos). Justificativa: as correções de segurança de 2026-11-02 foram portadas para 8.x e 7.x, mas novos recursos (SVG, fontes variáveis, CoreAudio) não.

**iPlug2.** `[fato]` O README descreve a licença como "zlib-like", permitindo uso em projetos fechados, e lista CLAP, VST2, VST3, AUv2, AUv3, AAX (Native) e WAM como alvos (S18). **[pendente]** confirmar o texto de LICENSE.txt.

**DPF.** `[fato]` DPF é ISC; o arquivo LICENSING.md tabula a licença efetiva por formato de destino: LV2 ISC, VST3 ISC (DPF não usa o SDK Steinberg, usa sua própria reimplementação "travesty"), CLAP MIT, AU ISC, VST2 BSD-3 (SDK "clean-room" de Xaymar), LADSPA/DSSI LGPLv2.1+ (S17). `[recomendação]` DPF é a opção mais limpa quando a prioridade é licenciamento 100% permissivo e Linux-first; perde para JUCE em UI, documentação e ferramentas.

**Faust.** `[fato]` Os releases oficiais listam 2.85.5 (2026-03-20) como mais recente visto, com backend AssemblyScript, `hysteresis.lib`, `debug.lib` e wrappers para o NeuralAmpModelerCore (S12). `[fato]` Pelo `debian/copyright` da 2.79.3, o padrão para "Files: *" (compilador) é GPL-2+ ou GPL-3+ conforme o arquivo; as bibliotecas DSP e os adaptadores `architecture/faust/dsp/*` são LGPL-2.1+ "with FAUST exception"; `architecture/vst.cpp` e `au-*.cpp` são BSD-3-clause; algumas arquiteturas (supercollider, dssi, csound) são GPL-3+ (S13). Isto importa para a pesquisa de clonagem: o **código C++ gerado** a partir de um `.dsp` carrega a licença das bibliotecas Faust que ele incorpora, e a "FAUST exception" existe justamente para liberar o código gerado — **[pendente]** ler o texto exato da exceção no cabeçalho de `stdfaust.lib` antes de afirmar que o gerado pode ser relicenciado livremente.

**Cmajor.** `[fato]` Dual GPLv3 / comercial; quem não usa sob GPLv3 precisa de licença comercial durante todo o período de distribuição de binários fechados; o limite de receita da licença comercial é o da organização inteira, não só da receita gerada com Cmajor (S14, seção "FAQs").

**RNBO.** `[fato]` O código gerado é dual: licença Cycling '74 para código exportado ou GPLv3; o engine que dá suporte ao código gerado é MIT; Cycling '74 mantém o copyright do **texto** gerado, não do algoritmo do usuário (S15; S16, parágrafos iniciais). `[fato]` Sob a licença Cycling '74, entidades com menos de US$ 200 mil de receita/financiamento anual têm licença automática e gratuita para venda/distribuição comercial; acima disso, contato com `licensing@cycling74.com` (S15, seção A). `[fato]` Para distribuir um VST3 feito com o template JUCE+RNBO comercialmente, a FAQ cita a necessidade de licença JUCE comercial e "licença Steinberg VST" (S16) — esta segunda parte está **desatualizada** desde a mudança do VST3 para MIT (S4/S6); contradição registrada em `99-lacunas-e-pendencias.md`.

---

## 3. Análise de compatibilidade com GPLv3 (para BAQUE e demais projetos abertos)

### 3.1 JUCE (AGPLv3) + plugin GPLv3
`[fato]` A GPLv3, seção 13, permite combinar uma obra GPLv3 com uma obra AGPLv3 em uma única obra combinada; a GPLv3 continua regendo a parte GPLv3 e a seção 13 da AGPLv3 (exigência de oferecer o fonte a usuários que interagem por rede) aplica-se à parte AGPLv3 (S20, GPLv3 §13). Logo, **BAQUE pode permanecer GPLv3 usando JUCE sob AGPLv3**. `[recomendação]` Declarar explicitamente no README e no cabeçalho dos fontes: "BAQUE é GPLv3; os módulos JUCE são usados sob AGPLv3 conforme GPLv3 §13". Justificativa: evita ambiguidade para quem fizer fork e torna claro que a cláusula de rede da AGPL incide sobre o JUCE, não sobre o DSP próprio.

### 3.2 VST3 (MIT) e CLAP (MIT)
`[fato]` Ambas MIT; sem obrigações além de manter aviso de copyright e licença (S6, parágrafo sobre termos MIT; S7). Nenhuma restrição a GPLv3.

### 3.3 AAX
`[fato]` Lado GPLv3 do dual disponível (S10). O obstáculo não é licença, é operacional: binários AAX só carregam no Pro Tools de varejo se assinados com ferramentas PACE obtidas via programa de desenvolvedores Avid (relatos consistentes em fóruns de desenvolvedores; **[pendente]** fonte primária Avid/PACE). `[recomendação]` Para BAQUE, publicar fontes com alvo AAX habilitável por opção de CMake e distribuir binário AAX só se houver cadastro no programa Avid; caso contrário, documentar como "compile você mesmo".

### 3.4 Faust como representação intermediária na clonagem
`[fato]` Compilador GPL; bibliotecas LGPL-2.1+ com exceção (S13). `[recomendação]` Tratar o `.dsp` como artefato de pesquisa sob licença própria do projeto e o C++ gerado como derivado das bibliotecas Faust (LGPL+exceção); só afirmar relicenciamento livre após ler a exceção (pendência P-03 em `99`).

### 3.5 Cmajor e RNBO
`[fato]` Ambos oferecem GPLv3 como alternativa (S14, S15). Compatíveis com projetos GPLv3; incompatíveis com distribuição fechada sem licença comercial.

---

## 4. Ranking de frameworks por critérios explícitos

Critérios (0–3 cada; soma máxima 15). Pesos iguais; o leitor pode repesar.
- **L** Licença compatível com GPLv3 e também com distribuição fechada sem custo (3 = permissiva; 2 = dual com GPL; 1 = dual com GPL mas cláusula de rede; 0 = proprietária).
- **F** Cobertura de formatos (VST3, AU, AUv3, AAX, CLAP, LV2, standalone).
- **M** Maturidade e ritmo de manutenção (releases numerados, patches de segurança).
- **U** Qualidade do stack de UI (renderização, HiDPI, WebView, acessibilidade).
- **E** Ecossistema para DSP/IA (bindings, exemplos, inferência neural, Faust).

| Framework | L | F | M | U | E | Total | Observação |
|---|---|---|---|---|---|---|---|
| JUCE 9 | 1 | 3 | 3 | 3 | 3 | **13** | AGPL penaliza L; resto é referência. |
| iPlug2 | 3 | 3 | 1 | 2 | 2 | 11 | Sem releases numerados; IGraphics sólido. |
| DPF | 3 | 2 | 2 | 1 | 1 | 9 | Sem AAX; UI minimalista. |
| nih-plug | 3 | 2 | 2 | 1 | 1 | 9 | Rust; CLAP-first; sem AU nativo (via clap-wrapper). |
| Cmajor | 2 | 2 | 2 | 2 | 2 | 10 | Linguagem, não framework; JIT. |
| Faust | 2 | 2 | 3 | 1 | 3 | 11 | Representação intermediária, não framework completo. |
| RNBO | 2 | 2 | 2 | 1 | 1 | 8 | Depende de Max; útil para prototipagem. |

`[recomendação]` Manter JUCE como base dos plugins de produção (BAQUE, Grano, AutoRemix) e usar Faust e, se útil, Cmajor como representações intermediárias na pesquisa de clonagem. Justificativa: soma dos critérios acima e o fato de que a única penalidade do JUCE (AGPL) é neutralizada pela GPLv3 §13 para projetos abertos.

---

## 5. Validadores e ferramentas (todas [pendente] de verificação de versão nesta rodada)
- **pluginval** (Tracktion) — validador multi-formato; **[pendente]** versão e licença.
- **auval** (Apple) — parte do macOS; sem versão própria.
- **VST3 Validator / VST3PluginTestHost** — distribuídos com o SDK; `[fato]` o TestHost v3.11.0 acompanha o SDK 3.8.1 (S5).
- **clap-validator** (free-audio) — listado no README oficial do CLAP como validador e suíte automática de testes (S7).
- **clap-wrapper** (free-audio) — adapta um CLAP para VST3, AUv2 e standalone (S7, seção "Adapters").

---

## 6. O que mudou em relação ao senso comum de 2024
1. VST3 deixou de ser dual (proprietário/GPLv3) e virou MIT (S4, S6).
2. JUCE deixou de ser GPLv3/comercial e virou **AGPLv3**/comercial, com EULA "JUCE 9" (S2).
3. AAX SDK ganhou alternativa GPLv3 no 2.8.0 e passou a vir embutido no JUCE (S10, S11).
4. CLAP chegou a 1.2.10 com extensões para trabalho em threads de fundo (S8).
