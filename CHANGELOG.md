# Changelog

Mudanças por versão / changes per version. Formato inspirado em [Keep a Changelog](https://keepachangelog.com/);
versões seguem `project(CIPHRA VERSION ...)` no `CMakeLists.txt`, com sufixo de pré-lançamento na tag (`v0.9.0-beta.1`).
A seção de cada versão vira a nota da Release (`scripts/notas_da_versao.sh`).

## [0.9.0-beta.1] — 2026-12-27

Primeiro beta distribuído pelo GitHub. / First beta distributed through GitHub.

**Português**
- CIPHRA (instrumento) e CIPHRA-Q (só MIDI) em VST3, CLAP e Standalone para Windows, macOS e Linux; AU no macOS.
- A cadeia inteira: QUEDA (rolos por física, superfícies Plana e Caos com a MESA), GOLPE (voz com amostra, 32 vozes),
  TINTA (modos Substituição, Entalhe, Positivo com VÉU e PINCEL) e a CHAVE (N1 = 16384 a 48 kHz).
- 42 parâmetros automatizáveis, MIDI out dos golpes, sidechain como portador, imagem presa ao compasso do host.
- Editor próprio (temas Fósforo e Caderno), ROLO ao vivo, LUPA ao vivo e sobre arquivo, Exportar revelação em PNG,
  medidores de Legibilidade, Ocultação e Margem.
- Carga de imagem (PNG/JPG) e de amostra (WAV/AIFF/FLAC); 7 presets de fábrica; estado salvo com a sessão.
- Limites conhecidos: tinta audível no modo padrão; CHAVE a 48 kHz; Standalone sem MIDI out; pacotes sem assinatura.

**English**
- CIPHRA (instrument) and CIPHRA-Q (MIDI only) as VST3, CLAP and Standalone for Windows, macOS and Linux; AU on macOS.
- The whole chain: QUEDA (physics-based rolls, Plana and Caos surfaces with the MESA), GOLPE (sample voice, 32 voices),
  TINTA (Substituição, Entalhe and Positivo modes with VÉU and PINCEL) and the CHAVE (N1 = 16384 at 48 kHz).
- 42 automatable parameters, MIDI out of the hits, sidechain as carrier, image locked to the host's bar.
- Own editor (Fósforo and Caderno themes), live ROLO, LUPA live and on a file, Export reveal as PNG, readability,
  concealment and masking-margin meters.
- Image (PNG/JPG) and sample (WAV/AIFF/FLAC) loading; 7 factory presets; state saved with the session.
- Known limits: audible ink in the default mode; CHAVE at 48 kHz; Standalone without MIDI out; unsigned packages.
