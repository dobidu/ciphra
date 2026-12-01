# Protocolo de escuta — AC-E1 (inaudibilidade da tinta, gate M5)

> **ADR-020 (2026-11-30):** sem ouvintes até o beta. Este protocolo segue válido, mas é aplicado aos beta testers no gate M5 (release público). No gate M2 entram o AC-E1a (Margem de mascaramento) e o AC-E1b (escuta cega do Carlos com a mesma página, informativa).

**Versão:** 1.0, 2026-11-07 (plano 04-06). **Critério:** ACCEPTANCE AC-E1, com o critério estatístico da ADR-019. **Fontes:** FONTES, seção "Escuta (plano 04-06)". Este protocolo resume e aponta seções; não transcreve as fontes.

## 1. Pergunta e hipótese

**Pergunta:** um ouvinte treinado distingue o portador puro do portador com a tinta no modo Substituição padrão?
- Substituição padrão: B = 4 Hz, c = 2 col/s, R = 64, CHAVE padrão, fases de Schroeder (ADR-017).
- Os dois sinais são nivelados por loudness.

**H₀:** o ouvinte responde ao acaso (p = 0,5 de acerto por tentativa).

**Método:** ABX duplo-cego (Clark 1982, só resumo lido; descrição secundária em FONTES).
- O ouvinte alterna livremente entre A, B e X, e X é A ou B por sorteio.
- Responde "X é A" ou "X é B".
- A BS.1116-3 tem outro método (triplo estímulo com referência oculta e escala de nota). Aqui ela entra só para ouvintes, treino, sessão, nível e ambiente. O MUSHRA (BS.1534-3) não serve: é para qualidade intermediária.

## 2. Critério de decisão (ADR-019)

| Item | Valor |
|---|---|
| Ouvintes × tentativas | ≥ 5 × 16 |
| Por ouvinte | binomial unilateral exato, α = 0,01 → rejeita H₀ com ≥ 14/16 acertos |
| Agregado (todas as tentativas) | binomial unilateral exato, α = 0,05 → com 80 tentativas, rejeita com ≥ 48/80 |
| AC-E1 passa | nenhum ouvinte nem o agregado rejeitam H₀ |
| Falsa reprovação (tinta inaudível) | 5,3 % (exato) |
| Poder: 5 ouvintes a 60 % / 70 % de acerto | 56 % / 98 % |
| Poder: um ouvinte isolado a 70 % / 80 % | 9,9 % / 35,2 % |

**Leitura honesta (Leventhal 1986, só resumo):** passar não prova inaudibilidade. Prova só que esta amostra não detectou com este poder, e o relatório registra o poder. **Reprovar** não reprova o projeto: aciona ADR para recalibrar B, R ou banda (ACCEPTANCE).

## 3. Ouvintes

- **Quantidade:** ≥ 5. A BS.1116-3 §3.3 sugere cerca de 20 para diferenças quase transparentes; 5 é o mínimo do AC, e o poder é registrado.
- **Perfil:** ouvintes com experiência em escuta crítica (produção, engenharia de áudio), conforme BS.1116-3 §3.1. Registrar a experiência declarada, a faixa etária e qualquer perda auditiva conhecida.
- **Triagem:** o ouvinte só faz as 16 tentativas depois de acertar o par de treino (§4).

## 4. Treino (BS.1116-3 §4.1, Anexo 3)

1. Explicar a tarefa com o texto padrão da página ABX: "X é igual a A ou a B; compare quanto quiser".
2. Par de treino exagerado (tinta no modo Positivo, SMR 0 dB, claramente audível), **com retorno** de acerto, até 4 acertos seguidos.
3. Ajustar o nível de escuta uma vez, confortável, no trecho de treino. Depois o nível **fica fixo** (BS.1116-3 §6) e é anotado. Se o ouvinte mudar o nível, isso vai para o registro.

## 5. Equipamento e ambiente

- **Fones** fechados ou com equalização de campo difuso (BS.1116-3 §7.3), ligados a uma interface com DAC de qualidade. Registrar o modelo dos fones e da interface.
- **Ambiente** silencioso: a BS.1116-3 §8.3.4.2 pede ruído de fundo ≤ NR 10–15. Sem medidor, registrar como "sala silenciosa" e o local.
- **Reprodução:** a própria página ABX (Web Audio). Troca na mesma posição com crossfade de 40 ms, sem clique (BS.1116-3 §4.2), e trecho em laço.

## 6. Estímulos

Gerados por `tools/render/ciphra_render` (só o núcleo C++) e nivelados por `tools/escuta/preparar.py`.

| Estímulo | Conteúdo |
|---|---|
| `par1..4` | 6 s cada, em 4, 10, 18 e 26 s da imagem de 32 s (rosto64). Portador = rolos Plana (e = 0,8, L = 1 s, um por segundo) com a amostra de teste do GOLPE a 48 kHz. Tinta = `tinta::Escrita` em Substituição padrão |
| `treino` | Mesmo portador; tinta no Positivo com VÉU SMR 0 dB |

- **Nivelamento:** loudness integrada (ITU-R BS.1770 pelo pyloudnorm, que implementa a -4; ver ressalva em FONTES). Cada par fica igualado ao puro, com resíduo ≤ 0,1 LU, registrado no manifest.
- **Pico:** depois, o conjunto inteiro é escalado para pico ≤ −1 dBFS.
- **Rastreabilidade:** o manifest guarda parâmetros, sementes e SHA-256.

## 7. Sessão

- **Uma sessão por ouvinte:** treino, depois 16 tentativas. Cada par 1–4 aparece 4 vezes, em ordem e com X sorteados pela semente do ouvinte.
- **Duração:** ≤ 20–30 min (BS.1116-3, Anexo 1). Com 16 tentativas não deve passar disso; se passar, pausar no meio e anotar.
- **Durante a sessão:** sem retorno de acerto. O ouvinte pode alternar quantas vezes quiser; a página registra trocas e tempo por tentativa.
- **Ao final:** a página baixa `abx_<ouvinte>.json`.

## 8. Registro e análise

1. Juntar os JSON em `out/escuta/resultados/`.
2. Rodar `python3 tools/escuta/analisar.py out/escuta/resultados/*.json`. Sai um relatório em Markdown com acertos e p por ouvinte, o agregado, o poder e o veredito pela ADR-019.
3. Copiar o relatório e o manifest (com os hashes) para `.paul/phases/` do plano em que a escuta for registrada.
4. Registrar o veredito do gate M2 em STATE. Se reprovar, abrir a ADR de recalibração.

## 9. Escuta exploratória (sem estatística)

Anotações livres, só para as pendências de escuta da fase 04. Não decide o AC-E1.

| Arquivo | O que ouvir |
|---|---|
| `explora_pincel_p0.wav` × `explora_pincel_p1.wav` | Positivo depois de 2 s de silêncio: o VÉU com p = 0 (E_lento em 0,1 Hz) demora a chegar ao nível? Incomoda? |
| `explora_troca_frio.wav` | Troca Positivo → Substituição no meio: o transitório de ~200 ms do banco frio se ouve? |
| `explora_pitch12.wav` × `explora_pitch0.wav` | Golpe a +12 st e a 0 st: a perda de agudos dos níveis por oitava (−6 dB em 12 kHz) incomoda? |

## 9b. AC-E1b: escuta cega do autor (ADR-020, plano 04-07)

- **Ouvinte:** o Carlos, numa página de semente própria e nova (`--ouvinte carlos:777`). Mesmo treino, mesmas 16 tentativas, mesmo JSON.
- **Quem conduz:** não há; a página cega o X. O ouvinte pode conhecer resultados objetivos anteriores, e isso fica registrado.
- **Análise:** `analisar.py --autor`, com o crítico de 14/16 (α = 0,01, o mesmo por ouvinte do AC-E1 com 5 ouvintes).
  - ≥ 14/16 é detecção e aciona a ADR de recalibração.
  - Abaixo disso, o resultado é "sem detecção" e, com n = 1, não aprova nada.
- **Registro:** fones, interface, sala, posição do volume e duração, como em §5 e §7.
- **Primeira aplicação:** 2026-12-01, 16/16 (`.paul/phases/04-acoplamentos/04-07-MARGEM.md`).

## 10. A definir pelo Carlos `[pendente]`

- Recrutamento dos ouvintes (quem, quantos acima de 5) e local.
- Fones e interface que serão usados.
- Data das sessões e quem conduz. Quem conduz não pode ser ouvinte; a página já cega o condutor.
