# Auditoria de aliasing da leitura do GOLPE (skill `aliasing-auditor`, plano 03-01, tarefa 3)

**Data:** 2026-11-06. **Módulo:** `golpe::Voz` (`src/core/golpe/Voz.cpp`) = `reference/golpe_ref.voz` (erro ≤ −153 dB, AC-2). **Medição:** feita no oráculo, que é idêntico ao C++ dentro dessa tolerância. Scripts e saídas em `.paul/phases/03-golpe/aliasing/` (venv numpy 1.26.4, scipy 1.17.1):

```bash
python .paul/phases/03-golpe/aliasing/measure_aliasing_golpe.py reference   # → saida.txt (A: tons; B: portador)
python .paul/phases/03-golpe/aliasing/mipmap_b.py reference                 # → saida_mipmap_b.txt
python .paul/phases/03-golpe/aliasing/os2.py reference                      # → saida_os2.txt
```

## 1. Classificação

Não é não linearidade nem oscilador (base 13 §1); é **reamostragem por interpolação** (base 10 §7). Duas fontes de componente espúria:

- **(a) Imagens da Hermite:** o kernel de 4 pontos não rejeita bem as imagens da amostra em k·fs_a. Isso acontece em qualquer r ≠ inteiro, inclusive abaixo de 1. Niemitalo 2001 (§3 p. 18) não dá número para o caso sem sobreamostragem; por isso a medição.
- **(b) Dobra em pitch-up:** com ρ = 2^(cents/1200) > 1, o conteúdo da amostra acima de fs/(2ρ) passa de fs/2 e dobra. A Hermite não tem pré-filtro.

A tabela de base 13 §8 cobre osciladores e não linearidades. Para reamostragem, as técnicas equivalentes são: pré-filtro por oitava (mip-map) para (b) e fonte sobreamostrada para (a).

## 2. Método

- **(A) Tons:** seno de pico 1 (0 dBFS) em f0 ∈ {1, 2, 5, 10, 15, 19} kHz na taxa da amostra. Leitura com cents ∈ {0, ±30, ±100, ±1200, ±2400}, fs_a/fs ∈ {48/48, 44,1/48, 48/44,1}.
  - Janela Blackman-Harris com 32 768 pontos, banda de 20 Hz a 20 kHz.
  - **SAR** = potência do tom esperado (f0·ρ) / potência do resto da banda.
  - **Pico** = maior componente espúria (dBFS). **A2k** = maior componente espúria abaixo de 2 kHz.
- **(B) Portador:** amostra de teste do golden (ruído com decaimento, espectro plano até fs_a/2, que é o pior caso). Comparada com a leitura quase ideal (sinc Kaiser de 512 taps com corte min(1, fs/(fs_a·r))·½).
  - O erro inclui a queda de agudos da Hermite, não só alias. É um número de "fidelidade total", não um SAR.

## 3. Resultados antes da mitigação `[medido]`

**Imagens (a)** são independentes de ρ e quase iguais nas três combinações de taxa. Valores de 48/48 com +30 cents (`saida.txt`):

| f0 | 1 kHz | 2 kHz | 5 kHz | 10 kHz | 15 kHz | 19 kHz |
|---|---|---|---|---|---|---|
| SAR (dB) | 88,3 | 73,5 | 48,9 | 29,0 | 16,5 | 8,7 |
| Pico espúrio (dBFS) | −94 | −76 | −50 | −30 | −18 | −12 |
| Queda do tom em relação a 1 kHz (dB) | 0 | 0 | 0 | −0,3 | −1,2 | −2,8 |

- **r inteiro:** com ρ = 1, ±1200 e +2400 em 48/48, não há imagem. O SAR fica em 91,8 dB, limitado pela quantização float32 da entrada e pela janela.
- **Conversão de taxa:** com 44,1 → 48 e 48 → 44,1 mesmo sem afinação, r não é inteiro e as imagens aparecem: 44,1/48 a 10 kHz dá 26,4 dB.
- **A2k:** varia de −17,8 dBFS (48 → 44,1, +2400 cents, tom de 15 kHz, todo dobrado) a −150 dBFS. Com ρ ≤ 1, fica entre −50 e −98 dBFS.

**Dobra (b)**, em pitch-up:

| Caso | Tom | Componente dobrada |
|---|---|---|
| +100 cents | 19 kHz → 20,1 kHz (acima de 20 kHz) | −12 dBFS |
| +1200 cents | ≥ 15 kHz | −0,0 a −4 dBFS |
| +2400 cents | ≥ 10 kHz | −0,4 a −1,5 dBFS |

Nos casos de +1200 e +2400 o tom inteiro vira alias inarmônico.

**Portador (B)**, SNR total na banda (`saida.txt`, bloco B):

| Faixa de ρ | SNR total | SNR abaixo de 2 kHz |
|---|---|---|
| ρ entre 0,25 e 1,06 | 11–15 dB | 37–72 dB |
| ρ = 2 | ≈ 0 dB | — |
| ρ = 4 | ≈ −5 dB | — |

O ruído plano até fs_a/2 é o pior caso; bumbo e caixa reais têm menos energia em agudos.

## 4. Mitigações medidas

**B. Pré-filtro por oitava (mip-map sem decimar)** (`saida_mipmap_b.txt`):
- **Como funciona:**
  - A FUNDIÇÃO guarda versões da amostra filtradas em fs_a/2^(L+1), com FIR Kaiser de 255 taps.
  - O nível L = ⌈log₂ r⌉ é escolhido **no disparo**. r é fixo por golpe (SPEC §3.6), então não precisa de crossfade entre níveis.
- **Resultado:**
  - A dobra cai de −0,0…−4 dBFS para **≤ −120 dBFS** em todos os casos.
  - O tom retido não muda: SAR igual ao de antes.
- **Custo:** CPU por amostra igual (uma Hermite). Memória: L_max + 1 cópias. Com afinação até +24 st e fs_a/fs = 48/44,1, r ≤ 4,35 → 4 níveis, ou 3 decimando os níveis altos.

**C. Fonte 2× sobreamostrada** (FUNDIÇÃO, `resample_poly` 2/1, Kaiser β = 10; `saida_os2.txt`):
- **Resultado:**
  - As imagens caem cerca de 20 dB. SAR sobe de 29,0 para 48,9 dB a 10 kHz e de 16,5 para 37,4 dB a 15 kHz.
  - Exceções perto de 19 kHz com fs_a/fs ≠ 1, onde o filtro de 2× já atenua o tom: 47,6 → 39,5.
- **Custo:** CPU igual, memória 2×.

**B + C (mip-map sobreamostrado):**
- O nível L fica em taxa 2·fs_a/2^L com corte fs_a/2^(L+1).
- Memória ≈ 2 + 1 + ½ + ¼ = 3,75× da amostra original (≈ 3,75 MB por slot com AMOSTRA_MAX = 2^18; ≈ 11 MB no triplo buffer).
- CPU igual.
- Não medido como conjunto: a soma dos dois resultados é `[recomendação]`.

## 5. Proposta (para o checkpoint)

**Limiar.** A base 13 não fixa um limiar numérico para alias de reamostragem `[pendente]`. Proposta `[recomendação]`:
- Nenhuma componente dobrada acima de −60 dBFS na faixa de PARAMS.
- SAR ≥ 40 dB para tons até 10 kHz.

Justificativa: o portador é ruído percussivo e a tinta fica entre −24 e 0 dB SMR (SPEC §4.5). Um alias a −60 dBFS fica abaixo da própria tinta na banda da CHAVE, e a dobra cheia de pitch-up é inarmônica e audível.

**Como a Hermite pura fica diante do limiar:**
- **Reprova** em pitch-up de 1 st ou mais com conteúdo agudo (dobra até 0 dBFS).
- **Reprova** no SAR de 10 kHz (29 dB).
- **Passa** com ρ ≤ 1 até 5 kHz.

**Opções:**
1. **aceitar:** Hermite pura em toda a faixa. Custo zero. A dobra é audível com afinação para cima.
2. **limitar:** golpe.afinacao ≤ 0 st e var_cents baixo. Exige ADR e mudança de PARAMS. Ainda sobram as imagens (29 dB a 10 kHz) e a dobra da conversão 48 → 44,1 (r = 1,088).
3. **mitigar no 03-02 (recomendado):** níveis por oitava (B) feitos pela FUNDIÇÃO e escolhidos no disparo. Adicionar a fonte 2× (C) só se o orçamento de memória permitir.
   - Custo de CPU zero no audio thread.
   - Memória 3–4× da Amostra.
   - A FUNDIÇÃO precisa de filtros FIR (fora do RT).
   - A `Amostra` vira uma estrutura de níveis.
   - Verificação: repetir `measure_aliasing_golpe.py` no C++ depois da mudança.

## Decisão

**Carlos, 2026-11-06: mitigar.** Níveis por oitava (B) no plano 03-02, construídos fora do audio thread e escolhidos no disparo; a fonte 2× (C) entra se o orçamento de memória permitir (decidir no 03-02 com o tamanho da Amostra). Verificação: repetir a medição no C++ depois da mudança.

## 6. Fontes e pendências

- Fontes: Niemitalo 2001 (§3, §6.4; FONTES); base 10 §7; base 13 §1, §2, §8 (adaptada: a tabela não cobre reamostragem).
- Pendente:
  - Limiar com fonte psicoacústica (Zwicker & Fastl está na lista de leitura paga).
  - Medição com amostras reais de bateria (FUNDIÇÃO, fase 04).
  - Medição de B + C em conjunto.

## 7. Depois da mitigação (plano 03-02) `[medido]`, 2026-11-06

Implementação em C++: `src/core/golpe/Niveis.{h,cpp}` e `Voz::disparar`. Verificação: teste `golpe.AC-1: dobra ≤ −60 dBFS e SAR ≥ 40 dB com f0 e fe ≤ 10 kHz (C++, depois da mitigação)` em `tests/test_golpe_niveis.cpp`.
- Mesma métrica da seção 2 (A), com uma diferença: Blackman-Harris de **16 384** pontos em vez de 32 768. Com AMOSTRA_MAX = 2^17, a amostra não cobre 32 768 saídas quando r = 4,35.
- Grade: 3 combinações de taxa × 6 tons × 9 valores de cents = 162 casos.

**Desenho final** (difere da variante B medida no §4):
- **Taxas dos níveis:** nível 0 é a fonte 2× (C). Os níveis 1 a 3 são feitos a partir do nível 0, com taxa = 8 × o corte (2·fs_a, fs_a e fs_a/2).
- **Por que não a variante B:** decimar como nela trazia de volta as imagens da Hermite perto do corte de cada nível (primeira medição do 03-02: SAR de 29 dB).
- **Escolha do nível:** o menor nível cuja dobra cai fora da banda audível (r·fs·k_L ≤ fs − 20 kHz), e não ⌈log₂ r⌉.
  - ⌈log₂ r⌉ cortava a banda já com +30 cents.
  - Com a regra nova, +30 cents a 48/48 continua no nível 0.

| Critério | Antes (Hermite pura, §3) | Depois (C++, níveis) |
|---|---|---|
| Pior componente dobrada na banda, tons com f0·ρ ≥ fs/2 | −0,0 dBFS (+12 st, 15 kHz) | **−105,8 dBFS** |
| Pior SAR com f0 e fe ≤ 10 kHz | 26,4 dB (44,1/48, 10 kHz) | **46,5 dB** (44,1/48, 10 kHz, nível 0) |
| 10 kHz, +30 cents, 48/48 | 29,0 dB | 48,9 dB |
| 5 kHz, +30 cents, 48/48 | 48,9 dB | 67,6 dB |

**O que ficou fora do critério (refinado neste plano, desvio D2 do 03-02):**
- **Tons de f0 > 10 kHz lidos devagar** (pitch-down ou 44,1 → 48): as imagens da Hermite continuam em 28–37 dB de SAR.
  - Exemplos: f0 = 19 kHz com −24 st, 32 dB; com 44,1 → 48 e −12 st, 28 dB.
  - Baixar isso pediria nível 0 a 4× (memória 7,5×).
- **Perda de agudos em pitch-up:** cada nível corta a fonte em fs_a/2^(L+1).
  - +12 st a 48 kHz: −6 dB em 12 kHz na saída.
  - +30 cents com 48 → 44,1: nível 1, −6 dB em ≈ 12,2 kHz.
  - A tabela mostra os tons removidos: SAR baixo com "pico" ≤ −140 dBFS, ou seja, sinal e alias somem juntos.
  - Pendente de escuta (fase 04). Níveis de meia oitava são a opção se a perda incomodar.
