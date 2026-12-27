# 06-05 — APPLY-LOG

## Task 1 — roteiro, hashes, auval e analisador (2026-12-27) — DONE_WITH_CONCERNS

Skill aplicada: plugin-test-harness.

- **Hashes** `[medido]` dos zips de macOS e Windows: pluginval 1.0.4 (`3c4c533b…`, `c08e61ce…`) e clap-validator 0.4.1
  (`bbec8cd7…`, `d935c3af…`). Os dois do clap-validator conferem com o digest do GitHub. Baixados num diretório
  vazio, nada executado. `Validators.cmake` cobre os três sistemas e o caminho do binário de cada zip; o do macOS
  fica em `binaries/`.
- **AU no CTest** (só macOS): `ciphra.au.instalar.*` copia o `.component` para `~/Library/Audio/Plug-Ins/Components` e
  reinicia o AudioComponentRegistrar (fixture). Depois rodam `ciphra.pluginval.au.*` (nível 10) e `ciphra.auval.*`
  (`auval -v aumu Cphr Lavd` / `aumi CphQ Lavd`; tipos conferidos em `JUCEUtils.cmake` 9.0.5).
- **`empacotar.sh`:** revisto para macOS e Windows. No Windows o runtime do MSVC fica estático
  (`CMAKE_MSVC_RUNTIME_LIBRARY`; o JUCE segue a propriedade).
- **`tests/test_plugin_hosts.cpp`:** o patch do AC-Q7 do roteiro no plugin inteiro, com host simulado em loop, a 48
  e 44,1 kHz, em blocos de 512, 441 e variáveis. 83 golpes por volta, a ±1 amostra do modelo. Grava as referências
  com `CIPHRA_WAV_AC_Q7`.
- **`tools/hosts/analisar_loop.py`** e autoteste (`ciphra.hosts.analisador`):
  - a limpa em 24 bits passa com −120,6 dB, a 48 kHz e a 44,1 kHz;
  - reprova duplicado (−12,4 dB), volta 1 ms fora (Δ = 48), rajada (−13,2 dB) e volta muda;
  - golpe mais fraco duplicado: −20,9 dB, 39 dB acima do limiar;
  - taxa diferente da referência → código 2.
- **Documentos:** `docs/beta/ROTEIRO-06-05.md`, `tools/hosts/README.md`, FONTES ("Validadores macOS/Windows e hosts
  reais") e TESTING ("Hosts reais").
- **Verificação:**
  - ctest 214/214 (212 + 2 novos); build sem avisos;
  - gen_golden --check: 45 arquivos, 0 divergência;
  - build-validacao reconfigurado no Linux (6 alvos); clap-validator 34/0/1/9 e 33/0/1/10, iguais ao 06-04.

**Preocupações:**
- Nada de macOS/Windows foi executado: hashes medidos, binários não.
- Os menus de host do roteiro são `[pendente]`: nenhuma documentação de host foi lida.
- A gravação no GarageBand depende do BlackHole e talvez de 44,1 kHz.

### Desvios
- **D1 (método do analisador):**
  - **Plano:** contar onsets por volta.
  - **Feito:** comparar a forma de onda de cada volta com a referência (posição, ganho e resíduo).
  - **Motivo:** a cauda do rolo chega a 3 ms entre golpes, com v até 0,015, e a contagem de onsets não é
    confiável. A comparação é mais sensível: o golpe mais fraco duplicado aparece 39 dB acima do limiar.
- **D2 (modelo do loop):**
  - **Plano:** os golpes depois do ponto de loop são descartados.
  - **Feito:** seguir o que o plugin faz pela SPEC §3.5 item 3, que reconstrói no salto os rolos ativos no PPQ
    atual. Com L = 2 compassos, entra a cauda do rolo do compasso anterior.
  - **Classificação:** spec do meu plano, não do produto. O teste do 01-02 já comparava voltas entre si, não contra
    "cortado".
- **D3:** referência também a 44,1 kHz. O GarageBand talvez não ofereça 48 kHz `[pendente]`.
- **D4:** runtime estático do MSVC no pacote do Windows. Não estava no plano, mas cabe no arquivo previsto
  (`empacotar.sh`). `[recomendação]`.
