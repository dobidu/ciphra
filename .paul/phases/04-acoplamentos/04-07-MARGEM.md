# 04-07 — Margem de mascaramento (AC-E1a) e escuta do autor (AC-E1b)

Data: 2026-11-30. Oráculo: `reference/mascaramento_ref.py` 04-07.1 (NMR do modelo FFT do PEAQ básico, Kabal 2003). Métricas: `reference/out/metricas_mascaramento.json`.

**Leitura honesta.** A Margem de mascaramento é uma **estimativa por modelo**, não prova de inaudibilidade nem de audibilidade (ADR-020).
- O PEAQ foi calibrado para codecs; ver as limitações em Delgado & Herre (FONTES).
- Na variante M, a fase é descartada.
- O nível absoluto depende da calibração: seno em escala cheia = 92 dB SPL (Kabal §2.4). Usei também ±10 dB como sensibilidade.

## Estímulos

`out/escuta/nivelado/`:
- par1..par4: Substituição padrão, B = 4 Hz, c = 2 col/s, R = 64, Schroeder.
- treino: Positivo com SMR 0 dB.
- Tudo a 48 kHz, PCM de 24 bits, nivelado por loudness.

Os SHA-256 dos 10 WAV batem com `out/escuta/manifest.json` (conferido em 2026-11-30). São 281 quadros por par, todos dentro da borda dos dados.

Banda da tinta (CHAVE padrão): f_0 ≈ 3000 Hz a f_63 ≈ 3738 Hz (δ = 11,72 Hz). Corresponde às bandas 59–65 do modelo (fc 3042–3784 Hz).

## Validação do oráculo (AC-1, AC-2)

- **Autoteste ok:** 109 bandas, calibração de 92,00 dB, sinal idêntico com 0 quadros perturbados, tom em ruído monotônico de −40 a 0 dB, borda dos dados.
- **GstPEAQ** (LGPL-2+, compilado fora do repo), na variante M:
  - par1: Total NMR_B 25,068 / 25,0677 dB e RelDistFrames_B 0,4911 / 0,4911;
  - treino: 30,125 / 30,1248 dB;
  - puro × puro: −130,982 / −130,9822 dB.

  Diferença ≤ 0,001 dB. Detalhes no APPLY-LOG.

## AC-E1a: resultado

Critério fixado no PLAN antes da medição: **0 quadros perturbados** (NMR máxima entre as bandas > 1,5 dB, Kabal eq. 118) em todos os 4 pares, na pior variante, com a calibração padrão.

| Caso (calibração padrão) | Variante | Total NMR_B (dB) | Quadros perturbados | RelDistFrames_B | NMR máx./quadro: máx. (dB) | p95 (dB) |
|---|---|---|---|---|---|---|
| Controle negativo (par1 puro × puro) | M / C | −130,98 | 0 | 0,000 | −113,4 | −113,7 |
| par1 | M | 25,07 | 138 | 0,491 | 60,8 | 42,6 |
| par1 | C | 25,07 | 206 | 0,733 | 60,8 | 42,7 |
| par2 | M | 25,32 | 128 | 0,456 | 61,8 | 42,4 |
| par2 | C | 25,32 | 205 | 0,730 | 61,8 | 42,5 |
| par3 | M | 25,64 | 146 | 0,520 | 61,3 | 43,7 |
| par3 | C | 25,65 | 215 | 0,765 | 61,3 | 43,7 |
| par4 | M | 23,74 | 130 | 0,463 | 59,0 | 41,1 |
| par4 | C | 23,74 | 185 | 0,658 | 59,0 | 41,1 |
| Controle positivo (treino, Positivo SMR 0 dB) | M | 30,12 | 221 | 0,786 | 63,3 | 49,2 |
| Controle positivo | C | 30,13 | 239 | 0,851 | 63,3 | 49,2 |

**Sensibilidade de calibração** (−10 / +10 dB):
- **Pares:** a fração de quadros perturbados vai de 0,43 a 0,80 nas duas variantes, e o Total NMR_B de 18 a 28,6 dB.
- **Controle negativo:** continua com 0 quadros.

O veredito não depende da calibração.

### Veredito: **AC-E1a REPROVA** (controles válidos)

Os controles se comportam como esperado: o negativo dá 0 quadros perturbados e o positivo dá > 0.

Margem mínima de mascaramento nos pares: −59 a −62 dB, ou seja, a perturbação fica até ~60 dB **acima** do limiar.

## Onde a tinta aparece (insumo para a ADR de recalibração)

**Em frequência:**
- Das células (banda × quadro) perturbadas, **≥ 91 %** ficam nas bandas da tinta (59–65).
- Fora delas, só a banda 58 (~2,93 kHz) aparece, nas saias do banco BP.
- Nenhum quadro é perturbado só fora da banda da tinta.
- Os piores pontos do par1 caem em 3,16–3,65 kHz.

**Energia da diferença (teste − referência) relativa à referência**, no par1, pelo espectro do arquivo inteiro:

| Faixa | Diferença |
|---|---|
| 2990–3750 Hz (banda da tinta) | −2,1 dB |
| 2500–2990 Hz | −11,5 dB |
| 3750–4500 Hz | −11,9 dB |
| 0–2500 Hz | −23,3 dB |
| 4500–24000 Hz | −27,0 dB |

**Em tempo:** a perturbação se espalha por todas as fases do segundo do rolo. Por décimo de segundo, entre 45 % e 93 % dos quadros ficam perturbados. O problema não está só nas caudas silenciosas entre golpes.

**Leitura** `[recomendação]`: a Substituição **troca** o conteúdo do portador na banda por linhas com envelope suavizado em δ/4 ≈ 3 Hz (Ē causal, 04-02). Na banda, a diferença tem a mesma ordem da energia do próprio portador (−2,1 dB). Para o modelo:
- os transientes dos golpes nessa faixa somem, porque o envelope a ~3 Hz não segue ataques de milissegundos;
- a estrutura fina por bin muda.

Isso fica bem acima do limiar. É consequência do desenho do modo, não um defeito pontual. A suspeita registrada em PROJECT ("a Substituição mexe no portador perto da banda: diferença de −14,3 dB, 97 % em ±1 kHz") aparece aqui na forma perceptual.

**Direções para a ADR de recalibração** (não executadas neste plano, por SCOPE LIMITS):
1. Medir a Margem nos outros modos com o mesmo oráculo: Entalhe, e Positivo com VÉU em SMR −24/−12 dB.
2. Reduzir a banda (R menor ou δ menor).
3. Misturar Substituição parcial com o portador original na banda.
4. Envelope mais rápido, limitado por c ≤ δ/2.

O oráculo já serve de métrica para comparar essas variantes.

## AC-E1b: escuta cega do autor

- **Data:** 2026-12-01.
- **Ouvinte:** Carlos.
- **Página:** `abx_carlos.html`, semente 777, que o Carlos nunca tinha visto.
- **Equipamento:** interface Universal Audio VOLT 2; fones Beyerdynamic DT 990 PRO de 250 Ω (abertos; o protocolo §5 pede fechados ou com equalização de campo difuso, e o desvio fica registrado).
- **Sala e posição do volume:** não informadas.
- **Conhecimento prévio:** o Carlos já conhecia o resultado do AC-E1a. Cada tentativa continua cega, porque o X é sorteado pela semente.
- **Integridade:** o SHA-256 dos estímulos no JSON é igual ao do manifest. Cópias em `04-07-abx_carlos.json` e `04-07-manifest-escuta.json`.

| Par | Acertos |
|---|---|
| par1 | 4/4 |
| par2 | 4/4 |
| par3 | 4/4 |
| par4 | 4/4 |
| **Total** | **16/16** |

- **Trocas:** 2 por tentativa (A → B → X), o mínimo.
- **Tempo:** 5,7–15,2 s por tentativa; 2,8 min nas 16.
- **`analisar.py --autor`:** crítico 14/16 (α = 0,01); p unilateral = 1/65536 ≈ 1,5·10⁻⁵ (`04-07-AC-E1b-relatorio.md`).

### Veredito: **detecção**
Abrir a ADR de recalibração (ADR-020).

Com n = 1, o resultado não generaliza para outros ouvintes. Mas 16/16 com o mínimo de trocas indica uma diferença fácil, e isso concorda com o AC-E1a: NMR da ordem de +40 dB no p95 dos quadros, na banda da tinta.

### Escuta exploratória
Notas não fornecidas no checkpoint `[pendente]`: PINCEL p0 × p1, troca fria e pitch +12 st. As pendências do STATE ligadas a elas continuam abertas.

## Checklist do gate M2 (ADR-020)

| Item | Estado |
|---|---|
| AC-T4 | ✓ (ρ₁ 0,8096, ρ₂ 0,3691, ΔE −1,92 dB; 04-02/04-03) |
| AC-E1a | ✗ **REPROVA** (≥ 185 quadros perturbados por par; controles válidos) |
| AC-E1b | ✗ **detecção** (16/16, p ≈ 1,5·10⁻⁵; n = 1) |
| Revisão RT do que o 04-07 adiciona | não se aplica: nada alcançável de `process()` |

**Consequência pela ADR-020:** AC-E1a negativo e AC-E1b com detecção → ADR de recalibração (B, R ou banda). As duas evidências, independentes (modelo e escuta), concordam: a Substituição padrão é audível sobre este portador. A decisão sobre o gate M2 e o próximo plano é do Carlos, no UNIFY.
