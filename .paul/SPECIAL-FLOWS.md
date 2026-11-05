# SPECIAL-FLOWS — CIPHRA

Skills do Projeto "Fábrica de Plugins de Áudio" que precisam estar carregadas antes do APPLY. Copiar as pastas das skills para `.claude/skills/` deste repositório (ver `CLAUDE.md` §Skills).

## Required Skills

| Skill | Work Type | Priority |
|-------|-----------|----------|
| /dsp-implementer | Qualquer módulo em `src/core/` (QUEDA, GOLPE, TINTA, BP, osciladores) | required |
| /rt-safety-reviewer | Toda mudança alcançável a partir de `process()`; fechamento de cada fase | required |
| /plugin-test-harness | Testes, CI, validadores, benchmarks (fases 00 e 06) | required |
| /aliasing-auditor | Leitura de amostra com variação de altura (fase 03); qualquer não linearidade nova | required |
| /paper-to-plugin-scout | Leitura de F2, F5 e fontes novas da GRAVURA (fase 07) | optional |
| /frontend-design | UI e LUPA (fase 05) | optional |
