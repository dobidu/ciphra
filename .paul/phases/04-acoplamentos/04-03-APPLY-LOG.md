# Registro do APPLY — 04-03

**Data:** 2026-11-06. **Branch:** `paul/04-03`, a partir de `paul/04-02`.

**Skills:**
- `/dsp-implementer`: DetectorBanda, VÉU/PINCEL, Escrita.
- `/rt-safety-reviewer`: Escrita e Positivo com VÉU.
- Ambas carregadas nesta sessão e aplicadas.
- `/aliasing-auditor`: não se aplica. O plano só tem filtros lineares; o crossfade é um ganho lento, e o quadrado do detector passa por LP ≤ δ/4.

**Decisões do Carlos no PLAN:**
- VÉU causal com RMS_tinta global;
- PINCEL como mistura lento ↔ rápido, só no Positivo;
- crossfade com filtros aquecidos.

Viraram a ADR-018 e a seção 28 do README.

## Tarefas

| # | Tarefa | Status | AC | Qualificação |
|---|---|---|---|---|
| 1 | ADR-017 na Substituição e AC-T4 remedido | DONE | AC-1 | PASS |
| 2 | ADR-018, oráculo do VÉU/PINCEL, DetectorBanda e VÉU no Positivo | DONE | AC-2 | PASS |
| 3 | tinta::Escrita com tinta.modo e crossfade; RT | DONE | AC-3, AC-4, AC-5 | PASS. A revisão RT achou o RT-09 no caminho normal e ele foi corrigido aqui (D4) |

## Evidência `[medido]`, 2026-11-06, Linux x86_64 (WSL2), gcc 13.3

**Testes e golden**
- `ctest` 105/105.
- TSan local (clang 18): 105/105, 0 avisos. Os 2 testes da guarda de alocação ficam pulados sob sanitizer (issue 00-01 C1).
- `nm` do núcleo: 0 símbolos `juce::`.
- `gen_golden.py --check`: 37 arquivos, 0 divergências.

**AC-1 (ADR-017)**
- Substituição com fases de Schroeder contra o golden regenerado: −152,4 dB. Blocos: max |Δ| = 1,2e-10.
- AC-T4 no C++, 32 s:

  | Métrica | C++ | Δ do oráculo | Limite |
  |---|---|---|---|
  | ρ₁ | 0,8096 | ≤ 3e-8 | ≥ 0,78 |
  | ρ₂ | 0,3691 | ≤ 3e-8 | ≤ 0,50 |
  | ΔE (FFT) | −1,92 dB | — | \|ΔE\| ≤ 3 dB |

- AC-T6 (oráculo, Schroeder): a queda de ρ₁ é 0,013 em MP3 128k e 0,011 em AAC 128k.
- Com as fases de semente o oráculo dá ρ₁ 0,8072 e ρ₂ 0,4418; fica registrado em `metricas_substituicao.json`.
- O Positivo continua com as fases da tabela: AC-T3 −130,1 dB.

**AC-2 (VÉU e PINCEL)**
- DetectorBanda contra `butter(4, banda)` do scipy: pior −279,8 dB (44,1, 48 e 96 kHz).
- RMS_tinta:

  | Fonte | Valor |
  |---|---|
  | C++ | 0,342683 |
  | Analítico | 0,342683 |
  | Numérico | 0,342698 (−4,3e-5 do analítico) |

- VÉU contra o golden (SMR −12, p = 0,5, c = 4): −145,0 dB. Blocos: max |Δ| = 3,7e-9.
- ρ por SMR × p a c = 4: os 9 casos ficam a ≤ 1,1e-7 do oráculo. Com p = 1:

  | SMR | ρ₁ C++ | ρ₂ C++ | SPEC §4.5 (ρ₁ / ρ₂) |
  |---|---|---|---|
  | −24 dB | 0,015 | 0,089 | 0,058 / 0,126 |
  | −12 dB | 0,295 | 0,336 | 0,284 / 0,324 |
  | 0 dB | 0,880 | 0,648 | 0,868 / 0,664 |

  A maior diferença para a SPEC é 0,043.
- Silêncio: a tinta sai nula, sem NaN. `setVeu` e `setPincel` recusam valores fora de PARAMS.

**AC-3 (Escrita × modos isolados)**
- Nos 4 modos e nos blocos {1, 64, 512, variável}: max |Δ| = 0. A Escrita é bit a bit igual aos modos isolados.

**AC-4 (troca, 12 transições)**
- Duração: exatamente 2400 amostras.
- Clique: |Δy| máximo na troca / no regime = 0,64–0,65 (limite 2).
- Excesso de RMS em janelas de 10 ms: ≤ +0,0001 dB com ganho igual. Com potência igual daria de +2,89 a +2,97 dB, o que confirma a curva escolhida.
- Entalhe ↔ Substituição: 0 reinícios do banco; a saída é o crossfade exato dos dois modos fixos (−210 dB e −400 dB depois da troca).
- Desligada/Positivo → modo BP: 1 reinício, banco frio. Saída × modo fixo depois da troca:

  | Modo novo | 50–100 ms | 100–200 ms | 200–400 ms |
  |---|---|---|---|
  | Entalhe | −9,6 dB | −32,7 dB | −51,6 dB |
  | Substituição | −8,2 dB | −25,7 dB | −45,6 dB |

- Pedido durante uma troca: fica guardado, e o último vence (teste próprio).

**AC-5 (RT)**
- 0 alocações em 3 fs × 1 e 2 canais, com troca de modo a cada 23 blocos, troca de tabela, io nulo, canal nulo e n = 0.
- `noexcept` garantido por `static_assert`.
- 60 s com FTZ desligado (Positivo e Substituição, 2 canais): 0 estados subnormais.
- Custo com 2 canais:

  | Caso | R = 64 | R = 128 |
  |---|---|---|
  | Substituição | 202 ns/amostra | 394 ns/amostra |
  | Positivo com VÉU | 51 ns/amostra | 96 ns/amostra |
  | Troca E ↔ S contínua (pior caso) | 236 ns/amostra (1,1 % de um núcleo a 48 kHz) | 492 ns/amostra (2,4 %) |

## Revisão RT de `Escrita::process` e `EscritaPositivo::process` com VÉU (skill `rt-safety-reviewer`)

**Grafo de chamadas**
- `Escrita::process` → `memcpy`.
- `EscritaPositivo::process`: `TriploBuffer::atualizar/leitura`; `aplicarTabela`, que chama `DetectorBanda::configurar` (aritmética complexa com 8 raízes, `tan`, `exp`, `pow`, só quando a banda muda) e `BancoOsc::configurar`; `EnvelopeColunas::pontos`; `BancoOsc::gerar`; `DetectorBanda::amostra`; `sqrt`.
- `EscritaPositivo::observar`.
- `renderBP` → `aplicarTabelaBP` (`BancoBP::configurar`, `PassaBaixaTPT::configurar`, `fasesSchroeder`, `BancoOsc::configurar`), `BancoOsc::reancorar/gerar/renormalizar`, `BancoBP::amostraPorLinha`, `PassaBaixaTPT::amostra`, `limparEstadosPequenos`.
- `std::cos` por amostra só durante a troca.

**Resultado por seção**
- **A:** sem alocação (todos os buffers são alocados no `prepare`), sem lock, I/O nem exceção. As lambdas não têm `std::function` e capturam por referência, sem alocar.
- **B:** `n` limitado por clamp; io nulo, canal nulo e n = 0 tratados; in-place, porque a entrada é copiada antes; bloco variável sem efeito (AC-3).
- **C:** um único consumidor do triplo buffer, o Positivo, sempre chamado primeiro. O núcleo BP detecta a troca de slot pelo endereço de `leitura()`, que muda a cada `atualizar` que consome uma publicação.
- **D:** BP, LP de Ē, detector e LPs do VÉU têm proteção anti-denormal (0 subnormais com FTZ off).

**Achados**
```
RT-09 [S3 → corrigido] src/core/tinta/EscritaPositivo.cpp — reancoragem a cada bloco com io nulo (02-02).
  Na Escrita isso virou caminho normal: o Positivo inativo recebe process(nullptr) todo bloco, com R × sin/cos por bloco,
  ou por amostra com blocos de 1. Correção: reancoragem preguiçosa (flag; reancora uma vez quando volta a gerar).
  Saída igual (AC-RT2 "tempo andando sem buffer" verde).
RT-16 [S3] src/core/tinta/Escrita.h setModo/setColunasPorS/setBanda/setVeu/setPincel — mesmo contrato de RT-07/RT-14:
  campos não atômicos, só no audio thread no início do bloco. O adaptador da fase 05 aplica o smoothing SB.
RT-15 (vale para a Escrita) [S3] — troca de linhas/B/δ zera o núcleo BP; troca de banda reprojeta o detector (8 raízes).
```

Caixas-pretas: libm (`tan`, `sin`, `cos`, `exp`, `pow`, `sqrt`, `floor`) e `std::complex`.

**Veredito parcial:** aprovado com S3. O relatório da fase será feito no 04-05.

## Desvios

| # | Desvio | Classe | Motivo |
|---|---|---|---|
| D1 | Crossfade de ganho igual, e não "potência igual" como dizia o texto da opção escolhida | spec (plano) | Previsto no plano e medido: com potência igual o nível subiria de +2,89 a +2,97 dB no meio da troca, porque as saídas compartilham o portador |
| D2 | Pedido de modo durante uma troca: fica guardado e começa quando a troca atual termina (o último vence). O plano dizia "termina a atual e começa a nova a partir do estado misturado" | code | Regra mais simples e sem descontinuidade: nunca há três modos ao mesmo tempo. Documentada em `Escrita.h` e testada |
| D3 | `EscritaPositivo::observar` (API nova) | code | Mantém o detector do VÉU aquecido quando o Positivo não é o modo ativo |
| D4 | RT-09 corrigido no `EscritaPositivo` (reancoragem preguiçosa) | code | Achado na revisão RT: a Escrita tornava o RT-09 o caminho normal |
| D5 | `queda_caos_*` restaurados de HEAD; MANIFEST com `nota_04_03` | code | Mesmo caso dos planos anteriores |
| D6 | Golden novo `tinta_veu_detector_sos.json` (SOS do scipy para o teste do detector) | code | Permite comparar com o projeto do scipy sem Python no teste |
| D7 | Detector alimentado pela média dos canais (o plano não especificava) | spec (ADR-018) | A tinta é a mesma em todos os canais; a ADR-018 registra |

## Preocupações

- **Nenhuma em aberto.**
- O valor de 0,1 Hz para E_lento é `[recomendação]` (ADR-018). Com p = 0, o VÉU leva alguns segundos para assentar depois de silêncio, e isso fica para a escuta do AC-E1.
- A partida fria Positivo → BP converge em cerca de 200 ms (−45 dB). Se incomodar na escuta, a alternativa é deixar o banco sempre ativo, a um custo de ~200 ns/amostra a mais no Positivo.
