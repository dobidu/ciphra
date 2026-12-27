# CIPHRA — Guia do testador (beta 0.9.0)

**[English](TESTER-GUIDE.en.md)** · Português

Obrigado por testar. Este guia leva uns 30 a 45 minutos e cobre o que mais nos ajuda a saber. Não precisa fazer tudo:
qualquer parte que você fizer e contar já vale.

## Antes de começar

- Instale pelo [guia de instalação](../INSTALAR.md). Anote o sistema, a DAW e as versões: o formulário vai pedir.
- Use **48 kHz** na DAW se puder (a CHAVE vale a 48 kHz). Outras taxas também valem como teste: conte qual usou.
- Volume baixo no começo: o CIPHRA é um instrumento de percussão e os presets chegam a −3,6 dBFS de pico.

## Roteiro

![A janela com as áreas numeradas: 1 preset, 2 CHAVE, 5 QUEDA, 6 GOLPE, 8 LUPA, 10 TINTA](../img/editor_anotado.png)


Faça na ordem; cada passo usa o anterior. Entre parênteses, a seção do [manual](../USAGE.md) que explica.

1. **Carregar.** Abra a DAW e ponha o CIPHRA numa faixa de instrumento. Ele aparece? A janela abre? (Primeiro som)
2. **Tocar.** Toque notas em vários tempos e velocities. Um rolo começa a cada nota? (Fluxo básico)
3. **Presets.** Passe pelos 7 presets do cabeçalho. Algum faz barulho estranho, estala ou fica mudo? (Presets)
4. **QUEDA.** Mude Duração, Restituição, Quantização e ligue Inverter. Troque a superfície para Caos. O rolo muda como
   o manual descreve? (Fluxo básico)
5. **Revelar.** Toque alguns rolos por uns 30 s e clique no indicador da CHAVE no cabeçalho. A imagem (um rosto)
   aparece na LUPA? Use Contraste e Normalizar por fileira. (A LUPA)
6. **Sua imagem.** Arraste um PNG ou JPG seu para a TINTA e escreva. Arraste uma amostra de caixa ou hat para o GOLPE.
   A imagem nova aparece na LUPA depois de tocar? (Carregar imagem, Carregar amostra)
7. **Exportar.** Menu ☰ → Exportar revelação… Abra o PNG gerado. (Exportar revelação)
8. **Salvar e reabrir.** Salve o projeto da DAW, feche e abra de novo. O som, a imagem e a amostra voltaram iguais?
9. **Automação e transporte.** Automatize um parâmetro (ex.: Restituição) e toque com a DAW em loop. Com o gatilho em
   Transporte (Avançado ▸ da QUEDA), o rolo acompanha o compasso? (Tempo da tinta)
10. **CIPHRA-Q** (opcional). Ponha o CIPHRA-Q antes de um sampler ou bateria da sua DAW. As notas chegam? (CIPHRA-Q)
11. **Teste de loop** (opcional, ajuda muito). Veja abaixo.

## O que nos interessa mais

- **Travou ou fechou a DAW** (anexe o relatório de crash do sistema).
- **Estalo, clique, ruído ou silêncio** onde não deveria haver.
- **CPU alta**: diga o buffer e a taxa de amostragem.
- **Ajuste perdido** ao salvar e reabrir.
- **A DAW não encontra ou recusa** o plugin.
- **Texto confuso** na janela ou nos manuais.

Também queremos saber o que você achou do som e da ideia: o formulário de impressões é para isso.

## Teste de loop (opcional)

Confere se o rolo se refaz igual a cada volta de um loop (critério AC-Q7 do projeto).

1. Projeto a **120 BPM, 4/4**, loop de **1 compasso** (do compasso 1 ao 2), repetição ligada.
2. CIPHRA com o preset **Padrão** e estes ajustes (Avançado ▸ de cada seção):
   - QUEDA: Gatilho = **Transporte**, Posições = **1**, Sincronizar **ligado**, Duração = **2 compassos**,
     Restituição = **0,95**;
   - GOLPE: Variação de altura **0**, Variação de início **0**, Corte × energia **0**;
   - TINTA: Escrita = **Desligada**.
3. Toque por pelo menos 10 voltas e grave a saída do CIPHRA num arquivo WAV (pela DAW: bounce/render ou gravando a
   saída numa faixa de áudio).
4. Ouça: todas as voltas devem soar iguais, sem buraco nem golpe duplicado na virada do loop.
5. Compacte o WAV em ZIP e anexe ao formulário **Relato de host** (o GitHub aceita ZIP nas issues; WAV solto
   não é aceito `[pendente]`). Até ~25 MB por arquivo `[pendente]`; 10 voltas a 48 kHz cabem. Nós rodamos o
   analisador (`tools/hosts/analisar_loop.py`) e respondemos na issue.

## Como contar

Precisa de uma conta no GitHub (gratuita). Escreva em português ou inglês.

| O que aconteceu | Formulário |
|---|---|
| Algo deu errado | [Bug](https://github.com/dobidu/ciphra/issues/new?template=bug.yml) |
| Como foi na sua DAW, mesmo que tudo tenha funcionado | [Relato de host](https://github.com/dobidu/ciphra/issues/new?template=host.yml) |
| O que achou do som, do uso, ideias | [Impressões](https://github.com/dobidu/ciphra/issues/new?template=impressao.yml) |

Uma issue por problema ajuda a acompanhar. Antes de abrir, veja se alguém já contou a mesma coisa na
[lista de issues](https://github.com/dobidu/ciphra/issues): um 👍 ou um comentário com o seu sistema também ajuda.

## Privacidade

As issues são públicas. Não anexe material com direitos de terceiros (músicas, imagens de outras pessoas) nem dados
pessoais. Para o teste, imagens e amostras suas ou de domínio público bastam.

## Atualizar

Quando sair uma versão nova, ela aparece em [Releases](https://github.com/dobidu/ciphra/releases), com as mudanças no
[CHANGELOG](../../CHANGELOG.md). Clique em **Watch → Custom → Releases** no topo do repositório para receber aviso.
Para atualizar, siga "Atualizar e desinstalar" no guia de instalação.
