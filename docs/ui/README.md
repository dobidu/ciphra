# UI/UX — CIPHRA

Proposta de UI/UX que alimenta a fase 05 (plugin; UI própria no plano 05-06, ADR-024). Até lá o plugin usa o editor genérico do JUCE (captura em `docs/img/editor.png`). **Somente leitura na implementação.** Mudança de layout ou de comportamento passa por ADR em `docs/DECISIONS.md`.

| Peça | Onde |
|---|---|
| Briefing (o que foi pedido) | `ciphra_ui_ux.md` (raiz do repositório). Ele ainda chama o plugin de "CIFRA" |
| Proposta (canvas Claude Design) | https://claude.ai/artifact/QjxK6mKnzP6weRE7wRhiqK |
| Cópia do canvas no repositório | `docs/ui/canvas/` (snapshot da versão `1793850786-cb3f`, copiado em 2026-11-05) |

Os arquivos `.dc.html` só renderizam dentro do canvas. No repositório eles valem como fonte de **cores, medidas, textos e estados**. A tabela `canvas.json` dá o tamanho de cada quadro.

## Quadros entregues (briefing §8)

| Entregável | Arquivo(s) | Conteúdo |
|---|---|---|
| E1 Tela principal 960 × 600 | `Main` (A), `Fosforo` (B) | Plana · Substituição · LUPA em N = 1024; cabeçalho com indicador CHAVE/δ, Saída, MIDI out, Bypass |
| E2 Revelação | `Revelacao`, `RevelacaoB`, componente `Lupa` (5 quadros) | 1024 → 4096 → 16384 (CHAVE) → Enquadrar → Piso −60 dB + Normalizar por fileira |
| E3 Caos | `CaosA`, `CaosB` | A mesma tela com `superficie="Caos"` |
| E4 Cargas | `Cargas`, `CargasB` | F4 imagem (5 estados, incluindo 2 erros) · F5 amostra (5 estados, incluindo aviso de portador fraco) |
| E5 Componentes | `Componentes`, `ComponentesB` | Knob, segmentado, toggle, campo numérico com unidade, indicador CHAVE/δ (3 estados), Legibilidade/Ocultação, marca de golpe, zona de soltar, fontes e cores com contraste |
| E6 CIPHRA-Q 600 × 360 | `Q`, `QB` | QUEDA + ROLO, só MIDI |
| Estados | `EstadoParado`, `EstadoInviavel`, `EstadoCPU` | Transporte parado · CHAVE inviável · CPU alta |
| E7 Notas de interação | `Notas` | Gestos, teclado/acessibilidade, estados vazios, controles além do kit JUCE |

## O que a proposta fixa `[recomendação]` (vem do canvas e ainda não tem ADR)

- **Troca de N é seca, sem morph.** Quatro valores: 1024, 4096, 16384 e 32768. O clique no indicador CHAVE vai direto para N1 e liga Enquadrar. Roda do mouse sobre a LUPA percorre os N.
- **Enquadrar** só fica ativo com N ≥ N1. O eixo vira banda da TINTA ±100 Hz × duração da imagem. Sem isso, a imagem ocupa cerca de 12 px na CHAVE.
- **LUPA:** a FFT roda na thread da UI e vai para tela por `drawImage`, sem shader. Taxa de repintura de 60 Hz, que cai para 10 Hz com CPU alta (4 Hz em N = 32768). O áudio nunca é afetado.
- **Controles próprios:** LUPA, Trajetória + linha do tempo, comportamento de Enquadrar, LookAndFeel do indicador CHAVE/δ. O resto usa o kit JUCE.
- **Acessibilidade:**
  - Ordem de Tab: cabeçalho → QUEDA → GOLPE → Rolo → LUPA → TINTA.
  - Nenhum estado é comunicado só por cor.
  - `juce::AccessibilityHandler` em todo controle.
- **Limites de carga:**
  - Imagem: até 128 fileiras × 1024 colunas.
  - Amostra: até 10 s.
  - Energia da amostra na banda da TINTA é medida ao carregar, com aviso.
- **Duas direções completas:**
  - **A, Caderno de laboratório:** IBM Plex Sans Condensed, IBM Plex Mono, Caveat; acento `#1B4D8F`.
  - **B, Fósforo:** Archivo Narrow, JetBrains Mono; acento `#5BF59A`.

## Pendências antes do APPLY da fase 05

| Pendência | Tipo |
|---|---|
| ✓ Direção: **B (Fósforo) padrão, A (Caderno) como tema** | ADR-022 (2026-12-01) |
| ✓ Termos de UI fora de `VOCABULARIO.md`: Enquadrar, Normalizar por fileira, Exportar revelação, Avançado, Gatilho, Relevo da mesa, Mesa → restituição, Contraste | ADR-029; VOCABULARIO v1.2 (2026-12-25) |
| ✓ **Conflito "Piso":** na LUPA vira **Contraste**; "Piso" fica só para o Piso de intervalo | ADR-022; entra na VOCABULARIO v1.2 no plano da UI (05-06) |
| ✓ Vista da LUPA (N, Enquadrar, Contraste, Normalizar) e tema são **estado de UI**, fora do APVTS | ADR-022; CPUI v2 (05-07) |
| ✓ LUPA ao vivo (E2): troca seca de N, clique na CHAVE → N1 + Enquadrar, roda do mouse, 60/10/4 Hz, teclado e leitor de tela | plano 05-07 |
| ✓ Exportar revelação (PNG 8 bits cinza + tEXt) e LUPA sobre arquivo (WAV/FLAC a 48 kHz, "◂ ao vivo") | plano 05-07; ADR-030 |
| Contraste contado do topo da vista (não de 0 dBFS); valores do canvas (−84/−60 dB) trocados por −24/−18 nas capturas da banda enquadrada | desvio D11 do 05-07, a confirmar com o Carlos |
| ✓ Cargas F4/F5 (soltar imagem com recorte, soltar amostra com energia na banda); amostra até 2,73 s (não 10 s), "rosto64 (padrão)"/"amostra de teste (padrão)" no lugar de "sem imagem/amostra", Cancelar a mais em Colunas demais | plano 05-08; ADR-031 |
| ✓ Seletor de preset de fábrica no cabeçalho do E1 | plano 05-08; ADR-031 (3) |
| ✓ Licenças das fontes: SIL OFL 1.1 nas cinco, conferidas nos OFL.txt | ADR-029; `FONTES.md` (UI e fontes, 2026-12-25) |
| O nome no briefing ("CIFRA") diverge do nome no canvas ("CIPHRA") | depende do ADR-002 |
