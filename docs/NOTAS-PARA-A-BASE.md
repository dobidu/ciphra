# Propostas para a base de conhecimento (a aplicar pelo Carlos no Projeto Claude)

## Para `99-lacunas-e-pendencias.md` §C (contradições)
1. **Documento EQUATION × resolução STFT.** Afirma linhas a ~5 Hz resolvidas com N = 8192. Com Hann (lóbulo de 4 bins, `10` §8) a 48 kHz, resolver δ exige δ ≥ ~2,5·fs/N = 14,6 Hz; 5 Hz exige N ≥ 24000. Correção: N1 = 16384 com δ = 11,72 Hz, ou N1 = 32768 para δ ≈ 5,9 Hz. Evidência: `reference/viabilidade.py`.
2. **Documento EQUATION × "dissolve no comum".** Tinta isolada mantém ρ₂ = 0,78 com N = 1024 (borra verticalmente, não some). Quem esconde é o portador. Evidência: `reference/out/metricas.json`.
3. **Documento EQUATION × PGHI no banco de osciladores.** PGHI reconstrói fase a partir de |STFT| (F1); banco de osciladores não precisa de reconstrução de fase.
4. **Documento BUCEPHALUS × "deslocamento de formantes ±30 cents".** Reamostragem desloca altura e formantes juntos; formante independente exige envelope espectral.
5. **Documento BUCEPHALUS × Gravidade.** Com L fixo, g não altera instantes (análise dimensional).
6. **Paginação de "Phase Vocoder Done Right"** (F3): 1006–1010 vs 976–980 em fontes secundárias.

## Para `22-mapa-de-oportunidades.md` (nova linha)
| # | Ideia | V | N | C | P | F | Total |
|---|---|---|---|---|---|---|---|
| O14 | CIPHRA: rolos por física que escrevem imagem oculta por resolução | 2 | 3 | 2 | 2 | 2 | 11 |
Justificativa das notas: V = 2 (núcleo RT é engenharia conhecida; GRAVURA e escuta são pesquisa); N = 3 (sem produto equivalente conhecido — **[pendente]** busca de mercado); C = 2 (estimativa ~100 Mflop/s por instância, SPEC §4.6, a medir); P = 2 (QUEDA vira módulo de rolo do BAQUE); F = 2 (PGHI e inversão por otimização publicados; mascaramento ainda heurístico).

## Para `15` §3 / BAQUE
QUEDA (molde + agendador) é independente de TINTA e pode ser extraído como módulo de rolos do BAQUE (mesma licença GPLv3, se ADR-001 for aceita).
