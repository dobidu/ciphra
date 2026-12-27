# CIPHRA 0.9.0 (beta) — Instalação

**[English](INSTALL.en.md)** · Português

Guia para instalar o CIPHRA a partir do GitHub, sem compilar nada. As fontes de cada caminho e menu estão em
`docs/FONTES.md` (seção "Distribuição pelo GitHub", verificado em 2026-12-27). O que ainda não foi conferido numa
máquina real está marcado `[pendente]`.

## O que vem no pacote

- **CIPHRA**: o instrumento (o rolo, o som dos golpes e a imagem escrita no som);
- **CIPHRA-Q**: só MIDI (o rolo vira notas para tocar outra bateria ou sampler);
- o **Standalone** do CIPHRA (aplicativo, sem DAW);
- os manuais (`USAGE.md`, `USAGE.en.md`), este guia em português e inglês, o guia do testador, a licença
  (`LICENSE.txt`, GPLv3) e as licenças de terceiros (`THIRD-PARTY-LICENSES.md` e a pasta `licencas/`).

| Sistema | Formatos | Requisito |
|---|---|---|
| Windows | VST3, CLAP, Standalone | Windows 10 (1607) ou 11, 64 bits |
| macOS | VST3, AU, CLAP, Standalone | macOS 11 ou mais novo; Apple Silicon e Intel no mesmo pacote |
| Linux | VST3, CLAP, Standalone | x86_64, glibc 2.35 ou mais nova (Ubuntu 22.04, Debian 12, Fedora 36 ou mais novos) `[medido]` |

Os mínimos de Windows e macOS seguem o JUCE 9.0.5 (README do JUCE, "Deployment Targets"); o do macOS é fixado em 11.0
no `scripts/empacotar.sh`. O do Linux vem da distribuição onde o CI compila (Ubuntu 22.04): o maior símbolo de glibc exigido é GLIBC_2.35
(`objdump -T` no log do ensaio da Release, run 52172331014).

## 1. Baixar e conferir

1. Abra a página **[Releases](https://github.com/dobidu/ciphra/releases)** e, na versão mais nova, baixe o ZIP do seu
   sistema e o `SHA256SUMS.txt`.
2. (Opcional, recomendado) Confira se o arquivo chegou inteiro. O número impresso tem de ser igual ao da linha do seu
   ZIP no `SHA256SUMS.txt`:
   - **Windows** (PowerShell): `Get-FileHash .\CIPHRA-0.9.0-beta.1-windows-x64.zip` (o padrão já é SHA-256; o
     PowerShell mostra em maiúsculas, o arquivo em minúsculas: tanto faz);
   - **macOS** (Terminal): `shasum -a 256 CIPHRA-0.9.0-beta.1-macos-universal.zip`;
   - **Linux**: `sha256sum -c SHA256SUMS.txt --ignore-missing` (diz `OK` na linha do seu ZIP).

## 2. Windows

### Desbloquear e extrair

O Windows marca arquivos baixados da internet ("Mark of the Web"). Tire a marca do ZIP **antes** de extrair, para que
os plugins extraídos não a herdem:
- botão direito no ZIP → **Propriedades** → marque **Desbloquear** → OK; ou
- no PowerShell: `Unblock-File .\CIPHRA-0.9.0-beta.1-windows-x64.zip`.

Depois, botão direito → **Extrair tudo…**.

### Onde copiar

Copie as pastas `.vst3` inteiras (são pacotes: não copie só o arquivo de dentro) e os arquivos `.clap`:

| Formato | Para todos os usuários (pede administrador) | Só o seu usuário |
|---|---|---|
| VST3 | `C:\Program Files\Common Files\VST3\` | `%LOCALAPPDATA%\Programs\Common\VST3\` |
| CLAP | `C:\Program Files\Common Files\CLAP\` | `%LOCALAPPDATA%\Programs\Common\CLAP\` |

Recomendamos a pasta de todos os usuários: é a que todas as DAWs procuram por padrão. Os caminhos do VST3 vêm da
documentação da Steinberg ("Plug-in Locations"); os do CLAP, da busca padrão do próprio CLAP (`include/clap/entry.h`).

O **Standalone** (`CIPHRA.exe`) pode ficar em qualquer pasta, por exemplo `C:\Program Files\CIPHRA\`.

### Aviso do Standalone

Na primeira vez, o Windows pode avisar que o `CIPHRA.exe` é de um editor desconhecido, porque o beta não tem assinatura
de código. Clique em **Mais informações → Executar assim mesmo**. `[pendente]`: a Microsoft descreve o aviso do
SmartScreen, mas não esse caminho de botões; ele é o descrito por terceiros e será conferido no 06-05. Os plugins
(VST3, CLAP) não passam por esse aviso: quem os carrega é a DAW.

## 3. macOS

### Extrair

Dê dois cliques no ZIP (o Utilitário de Arquivo extrai numa pasta ao lado).

### Onde copiar

No Finder, menu **Ir → Ir para a Pasta…** (⇧⌘G) e cole o caminho. A pasta `~/Library` fica escondida; esse atalho
abre direto.

| Formato | Só o seu usuário | Para todos os usuários |
|---|---|---|
| VST3 | `~/Library/Audio/Plug-Ins/VST3/` | `/Library/Audio/Plug-Ins/VST3/` |
| AU (`.component`) | `~/Library/Audio/Plug-Ins/Components/` | `/Library/Audio/Plug-Ins/Components/` |
| CLAP | `~/Library/Audio/Plug-Ins/CLAP/` | `/Library/Audio/Plug-Ins/CLAP/` |

Se a pasta `VST3`, `Components` ou `CLAP` não existir, crie. O **Standalone** (`CIPHRA.app`) vai para `Aplicativos`.

### Liberar o aviso de segurança

O beta não é notarizado pela Apple (não há conta Apple Developer; ADR-020). Os arquivos têm só assinatura ad hoc, e o
macOS bloqueia o que veio da internet.

**Plugins** (`.vst3`, `.component`, `.clap`): depois de copiar, abra o **Terminal** e rode (é seguro rodar as linhas
dos formatos que você não copiou; elas só avisam que o arquivo não existe):

```bash
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/CIPHRA.vst3 ~/Library/Audio/Plug-Ins/VST3/CIPHRA-Q.vst3
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/CIPHRA.component ~/Library/Audio/Plug-Ins/Components/CIPHRA-Q.component
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/CLAP/CIPHRA.clap ~/Library/Audio/Plug-Ins/CLAP/CIPHRA-Q.clap
```

`[recomendação]`: o comando tira o atributo de quarentena que o macOS põe no download e o Utilitário de Arquivo passa
para os arquivos extraídos. A Apple não documenta esse caso para plugins; a conferência num Mac é do 06-05.

**Standalone** (`CIPHRA.app`): abra uma vez; quando o aviso aparecer, vá em **Ajustes do Sistema → Privacidade e
Segurança**, role até o fim e clique em **Abrir Mesmo Assim**, depois confirme (pode pedir a senha). Desde o macOS 15
(Sequoia), o atalho de Control-clique → Abrir não serve mais para isso (Apple). Também funciona o `xattr` acima:
`xattr -dr com.apple.quarantine /Applications/CIPHRA.app`.

## 4. Linux

### Dependências

O CIPHRA usa bibliotecas que uma distribuição de desktop já traz. O binário liga direto só em fontconfig e freetype
(e na biblioteca padrão do C++); o Standalone também em ALSA (`libasound.so.2`) `[medido]` (`ldd`, 06-06). O X11
(`libX11.so.6`, `libXext.so.6`) é aberto pelo JUCE quando a janela abre (`juce_XSymbols_linux.h`) e por isso não
aparece no `ldd`. Para conferir se falta alguma, depois de
copiar:

```bash
ldd ~/.vst3/CIPHRA.vst3/Contents/x86_64-linux/CIPHRA.so | grep "not found"
```

Sem saída = nada falta. Se aparecer uma biblioteca, instale o pacote que a contém pelo gerenciador da sua distribuição
(`apt`, `dnf`, `pacman`). Para o Standalone usar JACK, o servidor JACK precisa estar rodando. A lista vem do JUCE
("Linux Dependencies") e do `ldd` no log da Release.

### Onde copiar

| Formato | Só o seu usuário | Para todos os usuários |
|---|---|---|
| VST3 | `~/.vst3/` | `/usr/lib/vst3/` ou `/usr/local/lib/vst3/` |
| CLAP | `~/.clap/` | `/usr/lib/clap/` |

```bash
mkdir -p ~/.vst3 ~/.clap
cp -r CIPHRA.vst3 CIPHRA-Q.vst3 ~/.vst3/
cp CIPHRA.clap CIPHRA-Q.clap ~/.clap/
```

O **Standalone** (`CIPHRA`) roda de qualquer pasta: `chmod +x CIPHRA && ./CIPHRA`.

## 5. Fazer a DAW encontrar o plugin

Feche e abra a DAW, ou peça uma nova busca de plugins. Os passos abaixo vêm dos manuais oficiais (FONTES); os nomes
dos menus podem mudar entre versões.

### Ableton Live 12

**Settings** (menu Options no Windows, menu Live no Mac) → aba **Plug-Ins** → ligue **Use VST3 Plug-In System
Folders** (e, no Mac, **Use Audio Units**) → **Rescan**. Alt/Option + Rescan apaga o cache e refaz a busca inteira. O
Live não carrega CLAP: use o VST3 (ou o AU no Mac). O CIPHRA aparece em Plug-Ins → CIPHRA.

### REAPER

**Options → Preferences** (no Mac, **REAPER → Settings**) → **Plug-ins → VST** → **Re-scan** (ou **Clear cache and
re-scan**). Para o CLAP: **Plug-ins → LV2/CLAP** → re-scan (CLAP desde o REAPER 6.71). `[pendente]`: passos lidos de
trechos do guia oficial, não da página inteira.

### Bitwig Studio 5

**Dashboard → Settings → Locations → Plug-in Locations**: confira se a pasta onde você copiou está na lista. O Bitwig
carrega CLAP e VST3 (há a opção "Prefer CLAP over VST"). `[pendente]`: o guia oficial não descreve o botão de nova
busca; reiniciar o Bitwig basta.

### FL Studio

**Options → Manage plugins** (Plugin manager) → marque **Verify plugins** → **Find installed plugins** (em algumas
versões, "Find more plugins"). CLAP desde o FL Studio 2024.1. O CIPHRA é um gerador (instrumento) e o CIPHRA-Q, um
efeito com saída MIDI. No Mac com Apple Silicon, a busca vale para o modo em que o FL está rodando (nativo ou Rosetta).

### Cubase

**Studio → VST Plug-in Manager** → **Rescan All** na barra de ferramentas (no Cubase 15 o botão é "Scan for new and
blocked plug-ins"; Shift + clique refaz tudo). Se o CIPHRA estiver na lista de bloqueados, reative por lá. O Cubase
carrega só VST3.

### Logic Pro e GarageBand

Use o AU (`.component`). No Logic: **Logic Pro → Settings → Plug-in Manager**; se o CIPHRA aparecer como "failed
validation", selecione e clique em **Reset & Rescan Selection**. Se não resolver: **Full Audio Unit Reset** e reinicie
o Logic. No Terminal, `killall -9 AudioComponentRegistrar` força o macOS a reler a lista de AUs. O GarageBand não tem
Plug-in Manager: copie o `.component`, rode o `killall` acima e reinicie o GarageBand `[pendente]`.

## 6. Atualizar e desinstalar

- **Atualizar:** baixe a Release nova e copie por cima (apague a pasta `.vst3`/`.component`/`.clap` antiga antes,
  para não misturar arquivos). No macOS, repita o `xattr`. Sessões salvas abrem na versão nova; se não abrirem, conte
  num relato de bug.
- **Desinstalar:** apague `CIPHRA.vst3`, `CIPHRA-Q.vst3`, `CIPHRA.clap`, `CIPHRA-Q.clap` (e no Mac
  `CIPHRA.component`, `CIPHRA-Q.component`) das pastas do passo 2, 3 ou 4, e o Standalone. O CIPHRA não grava nada
  fora dessas pastas além das configurações de áudio do Standalone, feitas pelo JUCE `[pendente]`.

## 7. Problemas comuns

| Sintoma | O que tentar |
|---|---|
| O plugin não aparece na DAW | Confira a pasta (passo 2–4) e se copiou a pasta `.vst3` inteira; faça a nova busca (passo 5); confira se a DAW é 64 bits |
| macOS: "não pode ser aberto" ou "está danificado" | Rode o `xattr` do passo 3 e reabra a DAW |
| macOS: o AU não aparece ou falha na validação | `killall -9 AudioComponentRegistrar`; no Logic, Reset & Rescan; no Terminal, `auval -v aumu Cphr Lavd` (CIPHRA) ou `auval -v aumi CphQ Lavd` (CIPHRA-Q) mostra o erro |
| Windows: a DAW não carrega o plugin | Desbloqueie o ZIP e extraia de novo (passo 2) |
| Linux: o plugin não carrega | Rode o `ldd` do passo 4 |
| Sem som | Toque uma nota (o gatilho padrão é Nota); confira a Saída no cabeçalho e o Bypass; no Standalone, Options → Audio/MIDI Settings |
| CPU alta | O indicador de CPU fica no cabeçalho; aumente o buffer de áudio da DAW e conte no relato qual buffer e taxa usou |
| Dá para ouvir a tinta | É esperado no beta (ver abaixo) |

## Limites conhecidos do beta

- **Standalone sem MIDI out** (ADR-032): use o VST3/AU/CLAP num host para mandar os golpes como notas.
- **A tinta da Substituição padrão é audível** sobre o portador (ADR-021). Ela fica oculta para os olhos, no
  espectrograma comum, mas não para os ouvidos. A recalibração vem depois do beta.
- **A CHAVE vale a 48 kHz.** Em outras taxas a imagem continua escrita, mas a Margem do medidor e a LUPA sobre arquivo
  pedem 48 kHz.
- **Sem assinatura** de código no macOS e no Windows (ADR-020, ADR-035).
- Exporte em WAV ou FLAC. MP3 e AAC a 128k baixam pouco a legibilidade `[medido]` (USAGE, "Para a obra sobreviver").

## Como relatar um problema

Abra uma issue pelo formulário certo (precisa de conta no GitHub), em português ou inglês:
- [Bug](https://github.com/dobidu/ciphra/issues/new?template=bug.yml) — travou, barulho estranho, ajuste perdido;
- [Relato de host](https://github.com/dobidu/ciphra/issues/new?template=host.yml) — como foi na sua DAW;
- [Impressões](https://github.com/dobidu/ciphra/issues/new?template=impressao.yml) — som, uso, ideias.

Diga o sistema e a DAW com as versões, o formato (VST3, AU, CLAP ou Standalone) e os passos. Para travamentos, anexe
o relatório de crash do sistema. A versão do CIPHRA aparece no menu ☰ → Sobre. O guia do testador
([GUIA-DO-TESTADOR.md](beta/GUIA-DO-TESTADOR.md)) diz o que vale testar.
