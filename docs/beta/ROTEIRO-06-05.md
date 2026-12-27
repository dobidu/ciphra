# Roteiro do plano 06-05 — validadores, kit e hosts reais (macOS, Windows, Linux nativo)

Versão 1.1, 2026-12-27 (revista no plano 06-06). Para o Carlos rodar nas três máquinas: Mac Apple Silicon, PC Windows e Linux sem hipervisor.
Cada parte é independente. Pode mandar uma máquina por vez: cada lote que chega já é analisado.

**Legenda.**
- `[fato]`: conferido no repositório ou no header da versão fixada.
- `[pendente]`: passo de host ou de sistema que não pude provar daqui. Se a tela for diferente do que está escrito,
  anote o que viu e siga. Isso também é resultado.

**Mudança do 06-06 (distribuição pelo GitHub).** O CI agora compila, testa e valida nos três sistemas e gera os
pacotes (`.github/workflows/ci.yml`, `release.yml`; resultados em `.paul/phases/06-qualidade/06-06-RESULTADOS.md`).
Por isso, no Mac e no Windows:
- **§2.2/§3.2 (build e testes) e §2.3/§3.3 (validadores) viram opcionais:** o CI já roda. Faça só se quiser conferir
  na sua máquina, ou se o CI falhar num ponto que só a máquina real explica.
- **§2.4/§3.4 (pacote):** use o ZIP da Release (ou do ensaio, link no RESULTADOS) em vez de compilar. O build local
  com `scripts/empacotar.sh` fica como alternativa.
- **Continuam só com você:** instalar como tester (§2.5/§3.5: Gatekeeper, SmartScreen), hosts reais (§2.6/§3.6, §4,
  §5) e o benchmark em Linux nativo (§1).

**Antes de começar** (todas as máquinas):
- Código: `git fetch && git checkout paul/06-05`. A branch precisa estar no GitHub: o push é feito antes de você
  começar.
- Saídas: crie `retorno-06-05/<maquina>/` (`mac`, `windows` ou `linux`) e ponha lá tudo o que a seção
  "O que devolver" pede.
- **Se o Windows for este mesmo PC do WSL:** use `E:\work\fabrica\ciphra\out\retorno-06-05\`, que eu leio direto.
  Senão, mande um zip.

---

## 1. Linux nativo — benchmark bruto (ADR-033)

O AC-P1 já passou pelo custo intrínseco (06-02). A ADR-033 pede conferir o p99,9 bruto do mesmo caso num Linux sem
hipervisor antes do gate M3. O limite é 25 % do prazo a 96 kHz e bloco 64, ou seja, ≤ 166,7 µs.

1. **Dependências** (Ubuntu/Debian; nomes do `docs/Linux Dependencies.md` do JUCE 9.0.5 `[fato]`; sem WebKit e sem
   curl, que o projeto desliga):
   ```bash
   sudo apt install build-essential cmake git libasound2-dev libjack-jackd2-dev ladspa-sdk libfontconfig1-dev \
        libfreetype-dev libx11-dev libxcomposite-dev libxcursor-dev libxext-dev libxinerama-dev libxrandr-dev \
        libxrender-dev libxi-dev
   ```
2. **Build** igual ao do 06-02 (RelWithDebInfo, gcc):
   ```bash
   cmake -B build-bench -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCIPHRA_BUILD_TESTS=OFF -DCIPHRA_BUILD_TOOLS=OFF
   cmake --build build-bench -j --target CIPHRA_bench
   ```
3. **Máquina quieta.** Feche navegador e IDE. Fixe o governador em desempenho, se houver:
   ```bash
   sudo cpupower frequency-set -g performance   # ou: echo performance | sudo tee /sys/devices/system/cpu/cpu*/cpufreq/scaling_governor
   ```
4. **Duas rodadas seguidas**, fixadas no núcleo lógico 4, como no 06-02:
   ```bash
   ./build-bench/benchmarks/CIPHRA_bench --nucleo 4 --json retorno-06-05/linux/bench-r1.json
   ./build-bench/benchmarks/CIPHRA_bench --nucleo 4 --json retorno-06-05/linux/bench-r2.json
   ```
5. **Descrição da máquina:**
   ```bash
   { uname -a; lscpu; gcc --version | head -1; cat /sys/devices/system/cpu/cpu4/cpufreq/scaling_governor; } \
       > retorno-06-05/linux/maquina.txt 2>&1
   ```

**Devolver:** `bench-r1.json`, `bench-r2.json`, `maquina.txt`.

---

## 2. Mac Apple Silicon

### 2.1 Pré-requisitos
- Xcode completo, ou só as ferramentas de linha de comando (`xcode-select --install`).
- CMake ≥ 3.25 (`brew install cmake`) e Git.
- Python 3 com numpy e scipy, opcional: com eles roda também o teste `ciphra.hosts.analisador`; sem eles ele dá SKIP.
- Rede na configuração: o CPM baixa o JUCE e o clap-juce-extensions; os validadores são baixados com hash fixado.

### 2.2 Build e testes
```bash
cmake -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build -j 2>&1 | tee retorno-06-05/mac/build.log
ctest --test-dir build --output-on-failure 2>&1 | tee retorno-06-05/mac/ctest.log
```
- Opcional desde o 06-06: o CI compila e testa no macOS (macos-15).
- Aviso ou falha aqui é resultado: mande o log inteiro, não corrija.

### 2.3 Validadores (AC-F1 no macOS)

Rodam:
- pluginval nível 10 no VST3 e no AU;
- `auval -v` nos dois AUs;
- validator do VST3 SDK;
- clap-validator.

```bash
cmake -B build-validacao -DCMAKE_BUILD_TYPE=Release -DCIPHRA_VALIDADORES=ON
cmake --build build-validacao -j 2>&1 | tee retorno-06-05/mac/build-validacao.log
ctest --test-dir build-validacao -L validadores -V 2>&1 | tee retorno-06-05/mac/validadores.log
```
- **Os testes `ciphra.au.instalar.*` copiam os `.component`** para `~/Library/Audio/Plug-Ins/Components/`,
  substituindo um CIPHRA AU que já esteja lá. Depois reiniciam o `AudioComponentRegistrar`, para o `auval` achar o
  componente novo. Esse passo é `[pendente]`.
- O pluginval abre a janela do plugin várias vezes. Deixe o Mac acordado: leva de 20 a 40 min.
- Se o macOS recusar abrir o `pluginval` ou o `clap-validator` por "desenvolvedor não verificado", rode
  `xattr -dr com.apple.quarantine build-validacao/_validadores` e repita o `ctest`. Anote que precisou.
- Logs do pluginval: copie a pasta `build-validacao/_validadores/logs/` para `retorno-06-05/mac/`.

### 2.4 Pacote do beta
```bash
bash scripts/empacotar.sh 2>&1 | tee retorno-06-05/mac/empacotar.log
P=out/beta/CIPHRA-0.9.0-macos-universal
{ lipo -archs "$P/CIPHRA.vst3/Contents/MacOS/CIPHRA"; lipo -archs "$P/CIPHRA.component/Contents/MacOS/CIPHRA";
  lipo -archs "$P/CIPHRA.clap/Contents/MacOS/CIPHRA"; codesign -dv "$P/CIPHRA.vst3" 2>&1; } \
    > retorno-06-05/mac/pacote.txt 2>&1
```
O esperado em `pacote.txt` é `x86_64 arm64` nos três binários e `Signature=adhoc`. Se o nome do binário dentro do
`.clap` for outro, ajuste a linha e anote.

### 2.5 Instalar como um tester (AC-2: INSTALAR e quarentena)
1. Simule um download: `xattr -w com.apple.quarantine "0081;00000000;Safari;" out/beta/CIPHRA-0.9.0-macos-universal.zip`.
   Ou mande o zip para você mesmo e baixe pelo navegador.
2. Abra o zip pelo Finder com dois cliques e siga `docs/INSTALAR.md` à risca:
   - copie VST3, AU e CLAP para as pastas do usuário;
   - **primeiro abra um host sem rodar o `xattr`**, e anote se o macOS bloqueou e com que mensagem;
   - depois rode os comandos `xattr` do INSTALAR e abra de novo.
3. Anote:
   - se cada formato apareceu no host;
   - se precisou do `killall -9 AudioComponentRegistrar`;
   - se o `CIPHRA.app` (Standalone) abriu.

### 2.6 Hosts no Mac
- **GarageBand (AU)**
- **Reaper (CLAP; e VST3/AU se der)**
- **Ableton Live (VST3 ou AU)**

Detalhes na seção 4.

**Devolver (Mac):**
- `build.log`, `ctest.log`, `build-validacao.log`, `validadores.log` e a pasta `logs/` do pluginval;
- `empacotar.log`, `pacote.txt`;
- as anotações da instalação (`instalar.txt`);
- os WAVs e anotações dos hosts (seção 4).

---

## 3. PC Windows

### 3.1 Pré-requisitos
- Visual Studio 2022 com a carga "Desenvolvimento para desktop com C++".
- CMake ≥ 3.25 no PATH (cmake.org) e Git for Windows (traz o Git Bash).
- Python 3 com numpy e scipy, opcional.
- Clone num caminho curto, como `C:\src\ciphra`, e ligue caminhos longos (`git config --global core.longpaths
  true`). As dependências do CPM criam caminhos fundos.

Todos os comandos abaixo rodam no **Git Bash**.

### 3.2 Build e testes
```bash
cmake -B build
cmake --build build --config RelWithDebInfo -j 2>&1 | tee retorno-06-05/windows/build.log
ctest --test-dir build -C RelWithDebInfo --output-on-failure 2>&1 | tee retorno-06-05/windows/ctest.log
```
- **É a primeira compilação do projeto com MSVC.** Erros de compilação são esperados e são exatamente o que
  preciso ver: mande o log inteiro.
- O gerador padrão é o Visual Studio, que é multiconfiguração. Por isso `--config` e `-C`.

### 3.3 Validadores (AC-F1 no Windows)

Rodam: pluginval nível 10 no VST3, validator do VST3 SDK e clap-validator.

```bash
cmake -B build-validacao -DCIPHRA_VALIDADORES=ON
cmake --build build-validacao --config Release -j 2>&1 | tee retorno-06-05/windows/build-validacao.log
ctest --test-dir build-validacao -C Release -L validadores -V 2>&1 | tee retorno-06-05/windows/validadores.log
```
Copie `build-validacao/_validadores/logs/` para `retorno-06-05/windows/`.

### 3.4 Pacote do beta
```bash
bash scripts/empacotar.sh 2>&1 | tee retorno-06-05/windows/empacotar.log
```
- O script liga o runtime estático do MSVC, para o tester não precisar do Visual C++ Redistributable.
- Para conferir, no "Developer Command Prompt for VS 2022":
  ```
  dumpbin /dependents out\beta\CIPHRA-0.9.0-windows-x86_64\CIPHRA.exe > retorno-06-05\windows\dependencias.txt
  ```
  Não deve aparecer `VCRUNTIME140.dll` nem `MSVCP140.dll`.

### 3.5 Instalar como um tester
1. Se puder, mande o zip para você mesmo (e-mail ou nuvem) e baixe pelo navegador. Assim ele chega com a marca de
   "baixado da internet", como chega para um tester.
2. Extraia e siga `docs/INSTALAR.md`: VST3 e CLAP nas pastas do usuário (`%LOCALAPPDATA%\Programs\Common\...`).
3. Anote:
   - se cada host achou os plugins na pasta do usuário. Se algum só achar em `C:\Program Files\Common Files\VST3`,
     anote qual: o INSTALAR muda;
   - a mensagem do SmartScreen ao abrir o `CIPHRA.exe`;
   - se o VST3 e o CLAP carregaram sem aviso.

### 3.6 Hosts no Windows
- **Ableton Live (VST3)**
- **Reaper (VST3 e CLAP)**

Detalhes na seção 4.

**Devolver (Windows):**
- `build.log`, `ctest.log`, `build-validacao.log`, `validadores.log` e `logs/`;
- `empacotar.log`, `dependencias.txt`;
- `instalar.txt`;
- os WAVs e anotações dos hosts.

---

## 4. Projeto de teste do AC-Q7 (todos os hosts)

**O que o AC-Q7 pede** (`docs/ACCEPTANCE.md`): loop de 1 compasso, com o rolo atravessando o ponto de loop. Quando o
host volta ao início, não pode haver golpe duplicado, preso ou em rajada, e o rolo seguinte começa no PPQ certo.

**Como eu julgo.** Com o patch abaixo, toda volta do loop tem de sair com a mesma forma de onda que o plugin dá num
host simulado. Esse resultado está conferido contra a física do rolo a ±1 amostra (`tests/test_plugin_hosts.cpp`).
O `tools/hosts/analisar_loop.py` compara cada volta da sua gravação com essa referência:
- a posição tem de ser exata;
- o resíduo tem de ficar ≤ −60 dB depois de ajustar o ganho.

Ou seja: basta gravar a saída do plugin de forma contínua enquanto o host faz o loop. Não é preciso olhar nem ouvir
nada.

### 4.1 Projeto
- **Taxa:** 48 kHz. Se o host não oferecer 48 kHz (o GarageBand talvez não ofereça `[pendente]`), use 44,1 kHz e
  anote. Tenho referência nas duas.
- **Tempo:** 120 BPM, compasso 4/4.
- **Loop:** ligado, do compasso 1 ao compasso 2 (exatamente 1 compasso = 2 s). Nenhum clipe MIDI é preciso: com o
  gatilho Transporte, o CIPHRA toca pela posição do host.
- **Faixa do CIPHRA:** volume em 0 dB, pan no centro, **nenhum efeito** na faixa e no master.
- **Gravação:**
  - pelo menos 12 voltas (24 s) seguidas;
  - WAV de 24 bits ou 32 bits float, sem normalizar e sem dither;
  - nada de MP3/AAC ou outro formato com perdas.

### 4.2 Patch do CIPHRA
Comece pelo preset **Padrão** e mude só isto. Os nomes são os que o host mostra na lista de parâmetros.

| Parâmetro | Valor |
|---|---|
| Gatilho | Transporte |
| Posições (Transporte) | 1 (só o passo 1) |
| Sincronizar | ligado |
| Duração L | 2 compassos |
| Restituição e | 0,95 |
| Variação de altura | 0 cents |
| Variação de início | 0 ms |
| Corte × energia | 0 |
| Escrita | Desligada |

Se um valor ficar errado, a análise reprova com resíduo alto já na primeira volta. Aí eu aviso antes de você gastar
tempo com os outros hosts.

### 4.3 Como gravar em cada host `[pendente]`

Os menus abaixo são da minha leitura geral dos hosts, não da documentação de cada versão. Se o caminho for outro,
o que importa é o resultado: **um arquivo contínuo com a saída do CIPHRA enquanto o loop roda.**

- **Ableton Live.** Coloque o CIPHRA numa faixa MIDI na Arrangement.
  1. Na Arrangement, ligue o loop sobre o compasso 1.
  2. Crie uma faixa de áudio com "Audio From" = a faixa do CIPHRA (Post FX) e Monitor "Off".
  3. Na Session dessa faixa de áudio, arme e grave num slot de clipe enquanto a Arrangement toca em loop. A gravação
     da Session não segue o loop, então o arquivo sai contínuo.
  4. O WAV fica em `Samples/Recorded` dentro do projeto.

  Taxa: Preferências → Audio → 48000.
- **Reaper.** Coloque o CIPHRA na faixa 1.
  1. Defina uma seleção de tempo de 1 compasso e ligue o repeat (Transport → Repeat).
  2. Na faixa 1, use o modo de gravação "Record: output (stereo)", arme a faixa e grave.
  3. O arquivo fica na pasta de mídia do projeto. Se o Reaper partir a gravação em takes por volta, mande o arquivo
     de mídia original, que é contínuo.

  Taxa: Project Settings → 48000.
- **GarageBand (só AU).** O GarageBand não manda a saída de uma faixa para outra faixa.
  1. Instale o BlackHole 2ch (gratuito; existential.audio) e escolha-o como saída de áudio do GarageBand.
  2. Grave a entrada BlackHole no Reaper do Mac, na mesma taxa, enquanto o GarageBand toca com o ciclo (cycle) ligado
     sobre o compasso 1.
  3. O CIPHRA vai como instrumento de software (AU).

  Se você preferir outro caminho de gravação sem perdas, serve.

**Nome dos arquivos:** `acq7-<host>-<so>-<formato>.wav`, por exemplo `acq7-live-win-vst3.wav`.

**Anotações por gravação** (num `hosts.txt`):
- versão do host;
- formato (VST3, AU ou CLAP);
- taxa e tamanho de bloco do áudio;
- se o host mostra o loop como esperado;
- qualquer coisa estranha que tenha ouvido.

**Mínimo para o gate M3:** uma gravação aprovada em cada um dos três hosts. Gravações a mais (outro formato, outro
sistema) entram como evidência extra.

---

## 5. Outros testes de host (anotar o que conseguir; o que não der vira pendência explícita)

1. **CIPHRA-Q como MIDI FX.**
   - **Reaper:** CIPHRA-Q antes de um sintetizador (ReaSynth), com o gatilho Transporte. Anote se os golpes viram
     notas e em quais formatos (VST3, CLAP, AU no Mac).
   - **Live:** CIPHRA-Q (VST3) numa faixa MIDI, com uma segunda faixa recebendo "MIDI From" dela.
   - **GarageBand:** anote se o CIPHRA-Q aparece na lista. Desconfio que o GarageBand não carrega MIDI FX
     `[pendente]`.
2. **Sidechain nulo** (pendência do 06-01, D3). Faça no Reaper; no Live também, se der.
   1. Escrita = Substituição, Portador = Sidechain, sem nada ligado ao sidechain. Toque e anote: não pode travar nem
      estourar.
   2. Ligue um sinal ao sidechain (no Reaper: envio para os canais 3/4 da faixa do CIPHRA).
   3. Desligue o envio com o host tocando. Anote o que ouviu.
3. **CLAP no Reaper:**
   - automação de um parâmetro (Restituição e) com o host tocando;
   - salvar o projeto, fechar, abrir de novo e conferir que o patch voltou;
   - se for fácil, mandar muito MIDI de entrada de uma vez (um clipe com centenas de notas no mesmo instante).
     Isso toca a pendência RT-33 do wrapper. Se não der, anote "não testado".
4. **Estado no Live e no GarageBand:** salvar e reabrir o projeto com o patch do AC-Q7; o patch tem de voltar igual.

---

## 6. O que devolver (resumo)

| Máquina | Arquivos |
|---|---|
| Linux nativo | `bench-r1.json`, `bench-r2.json`, `maquina.txt` |
| Mac | `build.log`, `ctest.log`, `build-validacao.log`, `validadores.log`, `logs/`, `empacotar.log`, `pacote.txt`, `instalar.txt`, `acq7-*.wav`, `hosts.txt` |
| Windows | `build.log`, `ctest.log`, `build-validacao.log`, `validadores.log`, `logs/`, `empacotar.log`, `dependencias.txt`, `instalar.txt`, `acq7-*.wav`, `hosts.txt` |

Para analisar uma gravação você mesmo, se quiser:
```bash
python3 tools/hosts/analisar_loop.py acq7-live-win-vst3.wav --referencia build/tests/hosts/referencia_loop_48000.wav
```
A referência sai do `ctest` (teste `ciphra.hosts.analisador`). Saída 0 = APROVA; o motivo de uma reprovação vem
impresso, com a volta e o trecho em ms.
