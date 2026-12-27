# CIPHRA

English · **[Português](README.pt-BR.md)**

Physics-generated drum rolls that write a hidden image into their own sound, readable only with the right analysis window.

> **Beta 0.9.0, pre-release.** VST3 / AU / CLAP plugin and Standalone app for Windows, macOS and Linux.
> Free software (GPLv3). The packages are not code-signed; the install guide shows how to allow them.

![Reveal: the same plugin output in an ordinary window and in the KEY](docs/img/revelacao.png)

*The same plugin output seen two ways. Left, in an ordinary spectrogram: only the roll. Right, with the CHAVE (the
KEY, a 16384-point window): the image appears.*

A body falls and bounces (**QUEDA**, "fall"). Each bounce becomes a hit played with a sample (**GOLPE**, "hit"). That
sound carries an image written in fine spectral lines (**TINTA**, "ink"), which only shows up in a spectrogram that uses
the **CHAVE** ("key"). The plugin has its own spectrogram to reveal the image (**LUPA**, "loupe"). The names stay in
Portuguese in the interface; the glossary is in the [manual](docs/USAGE.en.md#glossary).

## Download

Get the ZIP for your system from the **[Releases](https://github.com/dobidu/ciphra/releases)** page (newest at the top):

| System | File | Formats |
|---|---|---|
| Windows 10/11 (64-bit) | `CIPHRA-<version>-windows-x64.zip` | VST3, CLAP, Standalone |
| macOS 11 or newer (Apple Silicon and Intel) | `CIPHRA-<version>-macos-universal.zip` | VST3, AU, CLAP, Standalone |
| Linux x86_64 | `CIPHRA-<version>-linux-x86_64.zip` | VST3, CLAP, Standalone |

Each package contains **CIPHRA** (the instrument), **CIPHRA-Q** (MIDI only: the roll becomes notes for your own drum
machine), the manuals in English and Portuguese, and the licenses.

## Install in 3 steps

1. **Extract the ZIP.** On Windows, before extracting: right-click the ZIP → Properties → tick **Unblock**.
2. **Copy the plugins to the system folder:**
   - Windows: `CIPHRA.vst3` and `CIPHRA-Q.vst3` into `C:\Program Files\Common Files\VST3\`;
   - macOS: `.vst3` into `~/Library/Audio/Plug-Ins/VST3/`, `.component` into `~/Library/Audio/Plug-Ins/Components/`;
     then allow the security prompt (see the guide);
   - Linux: `.vst3` into `~/.vst3/`, `.clap` into `~/.clap/`.
3. **Ask your DAW to rescan plugins** and load CIPHRA on an instrument track.

Full walkthrough, with CLAP, Standalone, checking the download and troubleshooting:
**[docs/INSTALL.en.md](docs/INSTALL.en.md)**.

## First sound in 2 minutes

1. Put CIPHRA on an instrument track (or open the Standalone).
2. Play any note: a roll starts. In the preset selector in the header, try **Caos na mesa** and **Rolo invertido**.
3. In the **LUPA** (the spectrogram in the middle of the window), click the **CHAVE** indicator in the header: the
   default image (a face) appears in the ink band after a few seconds of playing.
4. Drag one of your PNGs onto the image zone of the **TINTA** panel, and a snare sample onto the **GOLPE** panel.

![The CIPHRA window (Fósforo theme): QUEDA, GOLPE, ROLO, LUPA with the meters, and TINTA](docs/img/editor.png)

| Caderno theme | CIPHRA-Q |
|---|---|
| ![Caderno theme](docs/img/editor_caderno.png) | ![CIPHRA-Q](docs/img/editor_q_fosforo.png) |

Full manual: **[docs/USAGE.en.md](docs/USAGE.en.md)**.

## Known issues

- **The ink is audible** in the default mode: the image is hidden from the eyes, not from the ears (band around
  3–3.8 kHz). Reducing this is planned after the beta.
- The **CHAVE is defined at 48 kHz**: at other rates the image is still written, but the meter's masking margin and
  the LUPA on a file require 48 kHz.
- The **Standalone has no MIDI out**; use the plugin in a DAW to send the hits as notes.
- The packages are **not code-signed** (macOS and Windows warn the first time).

## Test it and tell us

The tester guide says what is worth trying and in which order: **[docs/beta/TESTER-GUIDE.en.md](docs/beta/TESTER-GUIDE.en.md)**.

To report (needs a GitHub account):
- **[Bug](https://github.com/dobidu/ciphra/issues/new?template=bug.yml)**: crash, strange noise, lost settings;
- **[Host report](https://github.com/dobidu/ciphra/issues/new?template=host.yml)**: how CIPHRA behaved in your DAW
  (even if everything worked);
- **[Impressions](https://github.com/dobidu/ciphra/issues/new?template=impressao.yml)**: sound, workflow, ideas.

Reports in English or Portuguese are both welcome.

## For developers

Building, testing, architecture and process (in Portuguese): **[docs/DESENVOLVIMENTO.md](docs/DESENVOLVIMENTO.md)**.
Contributing: [CONTRIBUTING.md](CONTRIBUTING.md). Changes per version: [CHANGELOG.md](CHANGELOG.md).

## License

GPLv3 ([LICENSE](LICENSE)). Uses JUCE 9.0.5 (AGPLv3) and clap-juce-extensions (MIT); full list in
[THIRD-PARTY-LICENSES.md](THIRD-PARTY-LICENSES.md).

> **The CHAVE is not encryption.** Anyone who tries long windows will find the image: it is a craft secret.

Author: Carlos Eduardo Batista (CI/UFPB, LAViD).
