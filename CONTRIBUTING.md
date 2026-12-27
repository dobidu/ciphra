# Contributing / Contribuir

**English.** CIPHRA is in beta. The most useful contribution right now is testing it and opening an issue with one of
the forms (bug, host report, impressions): see the [tester guide](docs/beta/TESTER-GUIDE.en.md). Pull requests are
welcome, but development follows a planned process (PAUL: plan → apply → unify) with strict real-time rules, so please
open an issue first to discuss larger changes. Code, comments and commit messages are written in Portuguese; English is
fine in issues and PR descriptions. Build and test instructions: [docs/DESENVOLVIMENTO.md](docs/DESENVOLVIMENTO.md).
By contributing you agree to license your work under the GPLv3 ([LICENSE](LICENSE)); no CLA or DCO sign-off is
required.

**Português.** O CIPHRA está em beta. A contribuição mais útil agora é testar e abrir uma issue por um dos formulários
(bug, relato de host, impressões): veja o [guia do testador](docs/beta/GUIA-DO-TESTADOR.md). Pull requests são
bem-vindos, mas o desenvolvimento segue um processo planejado (PAUL: plan → apply → unify) com regras rígidas de tempo
real (ver [CLAUDE.md](CLAUDE.md)); para mudanças maiores, abra uma issue antes. Código, comentários e commits são em
português. Compilar e testar: [docs/DESENVOLVIMENTO.md](docs/DESENVOLVIMENTO.md). Ao contribuir, você licencia o seu
trabalho sob a GPLv3 ([LICENSE](LICENSE)); não há CLA nem exigência de DCO.

## Documentation / Documentação

Tester-facing documents exist in both languages; Portuguese is the reference text and English is a translation
(`X.md` ↔ `X.en.md`; `README.pt-BR.md` ↔ `README.md`). `python3 tools/docs/conferir_docs.py` checks that each pair
has the same sections, that relative links resolve and that the issue forms are valid.
