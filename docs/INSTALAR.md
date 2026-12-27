# CIPHRA 0.9.0 (beta fechado) — Instalação

Beta por convite (ADR-020). O pacote traz:
- **CIPHRA** (instrumento, com a imagem escrita no som);
- **CIPHRA-Q** (só MIDI: o rolo físico vira notas);
- o **Standalone** do CIPHRA;
- este arquivo, o manual (`USAGE.md`), a licença (`LICENSE.txt`, GPLv3) e as licenças de terceiros
  (`THIRD-PARTY-LICENSES.md` e a pasta `licencas/`).

**Formatos por sistema:**
- **macOS:** VST3, AU, CLAP e Standalone;
- **Windows:** VST3, CLAP e Standalone;
- **Linux:** VST3, CLAP e Standalone.

O CLAP passou no clap-validator 0.4.1 no Linux (plano 06-04, ADR-012). No macOS e no Windows ele é conferido no 06-05.

## Onde copiar

Os caminhos do VST3 vêm da documentação da Steinberg ("Plug-in Locations", VST 3 Developer Portal, verificado em
2026-12-26, `docs/FONTES.md`). Copie a pasta `.vst3` inteira, que é um pacote: não copie só o arquivo de dentro.

| Sistema | VST3 (só o seu usuário) | VST3 (todos os usuários) | AU |
|---|---|---|---|
| macOS | `~/Library/Audio/Plug-Ins/VST3/` | `/Library/Audio/Plug-Ins/VST3/` | `~/Library/Audio/Plug-Ins/Components/` ou `/Library/Audio/Plug-Ins/Components/` |
| Windows | `%LOCALAPPDATA%\Programs\Common\VST3\` | `C:\Program Files\Common Files\VST3\` | — |
| Linux | `~/.vst3/` | `/usr/lib/vst3/` ou `/usr/local/lib/vst3/` | — |

O caminho do AU no macOS é `[recomendação]` (base 17 §7) e será conferido no 06-05.

Os caminhos do CLAP vêm da busca padrão escrita no próprio CLAP (`include/clap/entry.h`, CLAP 1.2.10, `docs/FONTES.md`).
O host também procura nas pastas da variável `CLAP_PATH`. Copie `CIPHRA.clap` e `CIPHRA-Q.clap`. No macOS eles são
pacotes (pastas), como o `.vst3`; no Linux e no Windows são arquivos.

| Sistema | CLAP (só o seu usuário) | CLAP (todos os usuários) |
|---|---|---|
| macOS | `~/Library/Audio/Plug-Ins/CLAP/` | `/Library/Audio/Plug-Ins/CLAP/` |
| Windows | `%LOCALAPPDATA%\Programs\Common\CLAP\` | `%COMMONPROGRAMFILES%\CLAP\` |
| Linux | `~/.clap/` | `/usr/lib/clap/` |

Depois de copiar, peça ao host para procurar plugins de novo, ou reinicie o host.

## macOS: assinatura ad hoc, sem notarização

O beta não é notarizado: não há conta Apple Developer (ADR-020). Os bundles têm só assinatura ad hoc. O Gatekeeper
bloqueia arquivos baixados com o atributo de quarentena. Para liberar, depois de copiar:

```bash
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/CIPHRA.vst3 ~/Library/Audio/Plug-Ins/VST3/CIPHRA-Q.vst3
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/CIPHRA.component ~/Library/Audio/Plug-Ins/Components/CIPHRA-Q.component
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/CLAP/CIPHRA.clap ~/Library/Audio/Plug-Ins/CLAP/CIPHRA-Q.clap
xattr -dr com.apple.quarantine /caminho/para/CIPHRA.app
```

Os AUs entram na lista do sistema depois de reiniciar o host. Se não aparecerem, rode `killall -9 AudioComponentRegistrar`
e abra o host de novo. Este passo e o anterior são `[pendente]`: serão conferidos num Mac no 06-05.

## Windows

O Windows pode avisar que o `CIPHRA.exe` (Standalone) é de editor desconhecido, porque o beta não tem assinatura de
código. Use "Mais informações → Executar assim mesmo". O VST3 e o CLAP não passam por esse aviso. `[pendente]` 06-05.

## Linux

O VST3 e o Standalone precisam das bibliotecas do sistema que o JUCE usa (ALSA, X11, freetype, fontconfig). Numa
distribuição de desktop elas já estão instaladas. Para o Standalone usar JACK, o servidor JACK precisa estar rodando.

## Limites conhecidos do beta

- **Standalone sem MIDI out** (ADR-032): use o VST3/AU num host para mandar os golpes como notas.
- **A tinta da Substituição padrão é audível** sobre o portador (ADR-021). Ela fica oculta para os olhos, no
  espectrograma comum, mas não para os ouvidos. A recalibração vem depois do beta.
- **A CHAVE vale a 48 kHz.** Em outras taxas a imagem continua escrita, mas a Margem do medidor e a LUPA sobre arquivo
  pedem 48 kHz.
- Exporte em WAV ou FLAC. MP3 e AAC a 128k baixam pouco a legibilidade `[medido]` (USAGE, "Para a obra sobreviver").

## Como relatar um problema

Mande para o Carlos:
- o sistema e o host, com as versões;
- o formato (VST3, AU, CLAP ou Standalone);
- os passos para reproduzir;
- se possível, a sessão salva ou o preset usado.

Para travamentos, inclua o relatório de crash do sistema. A versão aparece no menu ☰ → Sobre.
