# 06-06 — Resultados do CI e da Release (AC-1, AC-2)

Registro por rodada (push → CI → classificação → correção). Ids dos runs em github.com/dobidu/ciphra/actions.

## Rodada 0 — antes do plano (run 52059850309, `paul/06-05`, 2026-12-27)

| SO | Resultado | Falha | Classificação |
|---|---|---|---|
| ubuntu-22.04 | 213/214 | `ciphra.t6.codec`: `ModuleNotFoundError: numpy` | CI (sem pacotes Python antes do ctest) |
| macos-latest | 212/214 | `ciphra.t6.codec` (idem); `fundicao.04-05 AC-2`: publicação 135,7 ms > 80 ms | teste: teto sem fonte; o contrato (50 + 200 ms) foi cumprido |

## Rodada 1 — run ci 52172331017, release 52172331014 (commit `71c167a`)

| Job | Resultado | Falha | Classificação |
|---|---|---|---|
| build-ubuntu-22.04 | ✓ (23 min) | — | — |
| validadores-ubuntu-22.04 | ✓ (21 min) | — | — |
| tsan-ubuntu-22.04 | ✓ (7,5 min) | — | — |
| pacote-ubuntu-22.04 (ensaio) | ✓ (19 min) | — | — |
| build/validadores/pacote macos-14 | ✗ em 1 s | "The configuration 'macos-14-arm64-us-xl' is not supported" | CI: runner aposentado em 2026-11-02 (runner-images #13518) → `macos-15` |
| build-windows-2022 | ✗ (26 min) | `std::aligned_alloc` (rt_alloc_guard.h), `M_PI` (test_plugin_portador), `__VERSION__` (bench) | code: portabilidade de testes/benchmark; o plugin compilou |
| validadores-windows-2022 | ✗ | `__VERSION__` (bench entra no build) | code (idem) |
| pacote-windows-2022 (ensaio) | ✗ na conferência | pacote gerado com a árvore completa; `dumpbin` não localizado | CI: caminho do dumpbin → `vswhere -find` |

## Rodada 2 — run ci 52175987384, release 52175987406 (commit `599204f`)

| Job | Resultado | Falha | Classificação |
|---|---|---|---|
| build-ubuntu-22.04 / validadores / tsan | ✓ / ✓ / ✓ | — | — |
| build-macos-15 | ✓ (7 min) | — | — |
| validadores-macos-15 (pluginval, VST3 validator, clap-validator, auval) | ✓ (7 min) | — | — |
| pacote-macos-15 (ensaio: universal, codesign ad hoc, minos 11.0) | ✓ (12 min) | — | — |
| validadores-windows-2022 | ✓ (30 min) | — | — |
| pacote-ubuntu-22.04 | ✓ | — | — |
| build-windows-2022 | ✗ | `C1060: compiler is out of heap space` em test_fundicao/test_analise (TriploBuffer<ImageTable>, ~6 MB por instância) | CI: 4 projetos × /MP no runner; o mesmo código compila no plugin → `--parallel 2`, `CL_MPCount=2`, toolset x64 |
| pacote-windows-2022 | ✗ na conferência | `dumpbin` do toolset 14.29 achado primeiro; o laço saiu sem mensagem (grep sem linha sob `pipefail`) | CI: toolset mais novo (`sort -V`), saída do dumpbin em arquivo e erro explícito |

## Rodada 3 — run ci 52179821048, release 52179820973

| Job | Resultado | Falha | Classificação |
|---|---|---|---|
| Linux (build, validadores, tsan, pacote) | ✓ | — | — |
| macOS 15 (build, validadores, pacote) | ✓ (pacote 51 min, fila de runner arm64) | — | — |
| build/validadores windows-2022 | ✗ em 1–3 min | `MSB1008: Only one project can be specified`: o Git Bash (MSYS) converteu `/p:…` em caminho | CI → opções com `-p:` |
| pacote-windows-2022 | ✗ na conferência | `LNK1181: cannot open input file 'C:\Program Files\Git\nologo'` (mesma conversão) | CI → `-nologo -dependents` |

## Rodada 4 — run ci 52185807709, release 52185807677 (commit desta rodada: opções com `-`)

| Job | Resultado | Falha | Classificação |
|---|---|---|---|
| Linux, macOS 15 (build, validadores, tsan) | ✓ | — | — |
| validadores-windows-2022 | ✓ | — | — |
| **release (ensaio) nos 3 SOs** | **✓** (pacote macOS 49 min, Linux 18 min, Windows 14 min) | — | — |
| build-windows-2022 | ✗ 56/218 | 162 testes: `No test cases matched` com o filtro em "?" (nomes com acento; argv em ANSI) | CI/ambiente: manifesto `activeCodePage` UTF-8 nos executáveis de teste (`tests/utf8.manifest`) |

Conferência do pacote Windows (dumpbin): `CIPHRA.exe` e os plugins dependem só de DLLs do sistema (KERNEL32, USER32,
GDI32, SHELL32, ole32…), sem vcruntime/msvcp `[medido]`.

## Rodada 5 — run ci 52191862673 (manifesto UTF-8)

| Job | Resultado | Falha | Classificação |
|---|---|---|---|
| Linux, macOS 15, validadores Windows | ✓ | — | — |
| build-windows-2022 | ✗ 212/218 | (a) 3 testes `plugin.AC-4` de estado: `SIGSEGV - Stack overflow` | teste: 3 `CIPHRAProcessor` locais (~570 KB cada, `sizeof` medido) > pilha padrão de 1 MB do MSVC; hosts criam no heap → `/STACK:8388608` nos testes |
| | | (b) `fundicao.04-05 AC-2`: publicação 313 ms > 250 ms | teste: 20× `sleep_for(1ms)` dentro do atraso medido; no Windows cada um dura ~15,6 ms (20 × 15,6 ≈ 313) → espera ativa de 1 ms. Código da FUNDIÇÃO correto |
| | | (c) `ciphra.t6.codec`, `ciphra.hosts.analisador`: `UnicodeEncodeError` (cp1252) no `print` com ρ₁/Δ | ambiente de teste → `PYTHONUTF8=1` nos dois testes |

## Rodada 6 — run ci 52195015326 (commit da rodada 5): **verde nos 3 SOs**

| Job | ubuntu-22.04 | macos-15 | windows-2022 |
|---|---|---|---|
| build + ctest | ✓ 218/218, golden 45 arquivos / 0 divergência | ✓ 218/218 | ✓ 218/218 |
| validadores | ✓ 6/6 | ✓ 12/12 (inclui AU: `auval`, pluginval sobre o `.component`) | ✓ 6/6 |
| tsan | ✓ | — | — |

O `release.yml` não rodou nesta rodada (o filtro de caminhos só dispara quando o empacotamento muda); o último ensaio
(run 52185807677, rodada 4) é verde nos 3 SOs e as mudanças depois dele foram só em testes.

## Conteúdo dos ZIPs do ensaio (run 52185807677, `gh run download`)

| ZIP | Tamanho | Conteúdo na raiz |
|---|---|---|
| `CIPHRA-0.9.0-beta.0-windows-x64.zip` | 24 MB | `CIPHRA.exe`, `CIPHRA.vst3/`, `CIPHRA.clap`, `CIPHRA-Q.vst3/`, `CIPHRA-Q.clap`, docs PT/EN, `CHANGELOG.md`, `LICENSE.txt`, `THIRD-PARTY-LICENSES.md`, `licencas/` |
| `CIPHRA-0.9.0-beta.0-macos-universal.zip` | 54 MB | `CIPHRA.app`, `.vst3`, `.component`, `.clap` (CIPHRA e CIPHRA-Q, com `_CodeSignature`), mesmos docs e licenças |
| `CIPHRA-0.9.0-beta.0-linux-x86_64.zip` | 24 MB | `CIPHRA` (Standalone), `.vst3`, `.clap` (CIPHRA e CIPHRA-Q), mesmos docs e licenças |

Observação: os `.md` dentro do ZIP citam `img/…` relativos e as imagens não vão no pacote; offline, o texto fica sem as
figuras (no GitHub elas aparecem). `[recomendação]` aceitável para o beta.

## Pendências `[pendente]` que ficam para o Carlos

- SmartScreen "Mais informações → Executar assim mesmo": sem fonte oficial (INSTALAR §2).
- Rótulos e caminhos de menu de DAW não lidos na fonte: GarageBand (nova busca de AU), REAPER (CLAP, leitura parcial).
- Limite de anexo de issue (~25 MB) e WAV puro não aceito: sem fonte lida (guias do testador).
- Capturas de instalação por SO/DAW (Gatekeeper, Desbloquear, listas de plugins): só podem vir das máquinas do Carlos.
- Instalar a partir de um ZIP do ensaio numa máquina limpa de cada SO (roteiro 06-05).
