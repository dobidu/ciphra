# CIPHRA

**[English](README.md)** · Português

Rolos de bateria gerados por física que escrevem uma imagem oculta no próprio som, legível só com a janela de análise certa.

> **Beta 0.9.0, pré-lançamento.** Plugin VST3 / AU / CLAP e aplicativo Standalone para Windows, macOS e Linux.
> Gratuito e livre (GPLv3). Os pacotes não são assinados; o guia de instalação mostra como liberar.

![Revelação: a mesma saída do plugin na janela comum e na CHAVE](docs/img/revelacao.png)

*A mesma saída do plugin vista de dois jeitos. À esquerda, num espectrograma comum: só o rolo. À direita, com a CHAVE
(janela de 16384 pontos): a imagem aparece.*

Um corpo cai e quica (**QUEDA**). Cada quique vira um golpe com o som de uma amostra (**GOLPE**). Esse som carrega uma
imagem escrita em linhas espectrais finas (**TINTA**), que só aparece no espectrograma com a **CHAVE**. O plugin traz
um espectrograma próprio para revelar a imagem (**LUPA**).

## Baixar

Baixe o ZIP do seu sistema na página de **[Releases](https://github.com/dobidu/ciphra/releases)** (a mais recente no
topo):

| Sistema | Arquivo | Formatos |
|---|---|---|
| Windows 10/11 (64 bits) | `CIPHRA-<versão>-windows-x64.zip` | VST3, CLAP, Standalone |
| macOS 11 ou mais novo (Apple Silicon e Intel) | `CIPHRA-<versão>-macos-universal.zip` | VST3, AU, CLAP, Standalone |
| Linux x86_64 | `CIPHRA-<versão>-linux-x86_64.zip` | VST3, CLAP, Standalone |

Cada pacote traz o **CIPHRA** (instrumento), o **CIPHRA-Q** (só MIDI: o rolo vira notas para a sua bateria), os
manuais em português e inglês e as licenças.

## Instalar em 3 passos

1. **Extraia o ZIP.** No Windows, antes de extrair: botão direito no ZIP → Propriedades → marque **Desbloquear**.
2. **Copie os plugins para a pasta do sistema:**
   - Windows: `CIPHRA.vst3` e `CIPHRA-Q.vst3` em `C:\Program Files\Common Files\VST3\`;
   - macOS: `.vst3` em `~/Library/Audio/Plug-Ins/VST3/`, `.component` em `~/Library/Audio/Plug-Ins/Components/`;
     depois libere o aviso de segurança (veja o guia);
   - Linux: `.vst3` em `~/.vst3/`, `.clap` em `~/.clap/`.
3. **Peça à DAW para procurar plugins de novo** e abra o CIPHRA numa faixa de instrumento.

Passo a passo completo, com CLAP, Standalone, conferência do arquivo baixado e solução de problemas:
**[docs/INSTALAR.md](docs/INSTALAR.md)**.

## Primeiro som em 2 minutos

1. Ponha o CIPHRA numa faixa de instrumento (ou abra o Standalone).
2. Toque uma nota qualquer: um rolo começa. No seletor de preset do cabeçalho, experimente **Caos na mesa** e
   **Rolo invertido**.
3. Na **LUPA** (o espectrograma no meio da janela), clique no indicador da **CHAVE** no cabeçalho: a imagem padrão
   (um rosto) aparece na banda da tinta depois de alguns segundos tocando.
4. Arraste um PNG seu para a zona da imagem no painel **TINTA** e uma amostra de caixa para o painel **GOLPE**.

![A janela do CIPHRA (tema Fósforo): QUEDA, GOLPE, ROLO, LUPA com os medidores e TINTA](docs/img/editor.png)

| Tema Caderno | CIPHRA-Q |
|---|---|
| ![Tema Caderno](docs/img/editor_caderno.png) | ![CIPHRA-Q](docs/img/editor_q_fosforo.png) |

Manual completo: **[docs/USAGE.md](docs/USAGE.md)**.

## O que sabemos que ainda não está bom

- **A tinta é audível** no modo padrão: a imagem fica oculta para os olhos, não para os ouvidos (banda de ~3–3,8 kHz).
  Reduzir isso está previsto depois do beta.
- A **CHAVE vale a 48 kHz**: em outras taxas a imagem continua escrita, mas a Margem do medidor e a LUPA sobre arquivo
  pedem 48 kHz.
- O **Standalone não tem MIDI out**; use o plugin numa DAW para mandar os golpes como notas.
- Os pacotes **não são assinados** (macOS e Windows avisam na primeira vez).

## Testar e contar o que achou

O guia do testador diz o que vale experimentar e em que ordem: **[docs/beta/GUIA-DO-TESTADOR.md](docs/beta/GUIA-DO-TESTADOR.md)**.

Para nos contar (precisa de uma conta no GitHub):
- **[Bug](https://github.com/dobidu/ciphra/issues/new?template=bug.yml)**: travou, fez barulho estranho, perdeu o ajuste;
- **[Relato de host](https://github.com/dobidu/ciphra/issues/new?template=host.yml)**: como o CIPHRA se comportou na
  sua DAW (mesmo que tudo tenha funcionado);
- **[Impressões](https://github.com/dobidu/ciphra/issues/new?template=impressao.yml)**: som, uso, ideias.

## Para desenvolvedores

Compilar, testar, arquitetura e processo: **[docs/DESENVOLVIMENTO.md](docs/DESENVOLVIMENTO.md)**. Contribuições:
[CONTRIBUTING.md](CONTRIBUTING.md). Mudanças por versão: [CHANGELOG.md](CHANGELOG.md).

## Licença

GPLv3 ([LICENSE](LICENSE)). Usa JUCE 9.0.5 (AGPLv3) e clap-juce-extensions (MIT); lista completa em
[THIRD-PARTY-LICENSES.md](THIRD-PARTY-LICENSES.md).

> **A CHAVE não é criptografia.** Qualquer pessoa que tente janelas longas encontra a imagem: é um segredo de ofício.

Autor: Carlos Eduardo Batista (CI/UFPB, LAViD).
