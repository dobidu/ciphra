---
name: aliasing-auditor
description: Analisa não linearidades e osciladores de um módulo DSP, mede o aliasing (razão sinal/alias, maior alias audível) com scripts reprodutíveis, e propõe a técnica adequada — oversampling, ADAA de 1.ª/2.ª ordem, PolyBLEP/PolyBLAMP — com estimativa de custo, usando a tabela de decisão de 13-qualidade-numerica.md. Use quando o usuário mencionar aliasing, saturação, clipping, wavefolding, sync, FM, "som digital/áspero em agudos", oversampling, ou pedir para validar antialiasing.
---

# aliasing-auditor

## Entradas
- O módulo (código C++, Faust, Python) ou a função não linear f(x) (analítica ou medida).
- Taxa de amostragem alvo e faixa de frequências de entrada esperada.
- Orçamento de CPU e latência admissível (ADAA adiciona ½ amostra; oversampling adiciona a latência do filtro).

## Procedimento
1. **Classificar** a fonte de alias (`13` §1): descontinuidade no sinal (saw/pulse/hard sync), na derivada (triângulo, hard-clip, retificação), não linearidade estática suave (tanh/atan), não linearidade forte (wavefolder), ou laço não linear (ladder saturado).
2. **Medir** (script Python/NumPy entregue junto):
   - Tons puros em f0 ∈ {1, 2, 5, 10, 15, 19} kHz a fs = 44,1 e 48 kHz, 1 s cada, amplitude nos níveis de uso.
   - Varredura exponencial 20 Hz–20 kHz para o mapa tempo-frequência.
   - FFT com janela Blackman-Harris; separar harmônicos (k·f0 mod fs) de não harmônicos.
   - Métricas: **SAR** (dB) = potência harmônica / potência não harmônica na banda audível; **A2k** = maior componente de alias abaixo de 2 kHz (dBFS); contar aliases > −90 dBFS.
3. **Propor** pela tabela de `13` §8, justificando com a classificação do passo 1 e os números do passo 2. Para ADAA, derivar F0 (e F1 para 2.ª ordem) e indicar o caso-limite ε; para PolyBLEP/BLAMP, indicar onde inserir a correção; para oversampling, propor L e o filtro (half-band IIR polifásico vs FIR) com latência.
4. **Verificar**: reaplicar a medição ao módulo corrigido; apresentar antes/depois (SAR, A2k, custo em ops/amostra ou tempo por bloco).
5. **Registrar** no relatório as fontes usadas (`13` D1–D13) e qualquer desvio do método publicado.

## Saída
`aliasing-report-<modulo>.md` com: classificação, tabela antes/depois, técnica escolhida e justificativa, custo, script de medição (`measure_aliasing.py`), e lista de pendências (p.ex. "F0 obtida numericamente; validar contra `13` D11").

## Regras
- Nunca recomende oversampling "por padrão": apresente a alternativa de custo menor quando existir (`13` D1, D10).
- Se f é medida (clonagem), diga explicitamente que ADAA numérica/PolyADAA é método recente (DAFx25/26) e que oversampling 4× é a baseline segura.
- Em laços não lineares, lembre que Newton tem número variável de iterações (`20` D3) e proponha limite.
