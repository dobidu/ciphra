# CIPHRA — Tester guide (beta 0.9.0)

English · **[Português](GUIA-DO-TESTADOR.md)**

Thank you for testing. This guide takes about 30 to 45 minutes and covers what helps us most. You do not have to do it
all: any part you do and report is useful. *Translation of [`GUIA-DO-TESTADOR.md`](GUIA-DO-TESTADOR.md).*

## Before you start

- Install with the [installation guide](../INSTALL.en.md). Note your system, DAW and versions: the form will ask.
- Use **48 kHz** in the DAW if you can (the CHAVE is defined at 48 kHz). Other rates are also a valid test: say which
  one you used.
- Keep the volume low at first: CIPHRA is a percussion instrument and the presets peak at up to −3.6 dBFS.

## Walkthrough

![The window with numbered areas: 1 preset, 2 CHAVE, 5 QUEDA, 6 GOLPE, 8 LUPA, 10 TINTA](../img/editor_anotado.png)


Go in order; each step builds on the previous one. In brackets, the section of the [manual](../USAGE.en.md) that
explains it.

1. **Load.** Open your DAW and put CIPHRA on an instrument track. Does it show up? Does the window open? (First sound)
2. **Play.** Play notes at various times and velocities. Does a roll start on each note? (Basic flow)
3. **Presets.** Go through the 7 presets in the header. Does any of them make a strange noise, click or go silent?
   (Presets)
4. **QUEDA.** Change Duração, Restituição, Quantização and turn on Inverter. Switch the surface to Caos. Does the roll
   change the way the manual describes? (Basic flow)
5. **Reveal.** Play some rolls for about 30 s and click the CHAVE indicator in the header. Does the image (a face)
   appear in the LUPA? Use Contraste and Normalizar por fileira. (The LUPA)
6. **Your image.** Drag one of your PNGs or JPGs onto the TINTA and write it. Drag a snare or hat sample onto the
   GOLPE. Does the new image show in the LUPA after playing? (Loading an image, Loading a sample)
7. **Export.** ☰ menu → Exportar revelação… Open the PNG it creates. (Export reveal)
8. **Save and reopen.** Save the DAW project, close it and open it again. Did the sound, the image and the sample come
   back the same?
9. **Automation and transport.** Automate a parameter (e.g. Restituição) and play with the DAW looping. With the
   trigger on Transporte (QUEDA's Avançado ▸), does the roll follow the bar? (Ink timing)
10. **CIPHRA-Q** (optional). Put CIPHRA-Q before a sampler or drum machine in your DAW. Do the notes arrive? (CIPHRA-Q)
11. **Loop test** (optional, very helpful). See below.

## What we care about most

- **A crash, or the DAW closing** (attach the system crash report).
- **Clicks, pops, noise or silence** where there should be none.
- **High CPU**: give the buffer size and sample rate.
- **Lost settings** after saving and reopening.
- **The DAW cannot find or rejects** the plugin.
- **Confusing text** in the window or in the manuals.

We also want to know what you thought of the sound and the idea: that is what the impressions form is for.

## Loop test (optional)

Checks that the roll is rebuilt identically on every pass of a loop (the project's AC-Q7 criterion).

1. Project at **120 BPM, 4/4**, **1-bar** loop (bar 1 to 2), repeat on.
2. CIPHRA on the **Padrão** preset with these settings (each section's Avançado ▸):
   - QUEDA: Gatilho = **Transporte**, Posições = **1**, Sincronizar **on**, Duração = **2 compassos** (bars),
     Restituição = **0.95**;
   - GOLPE: Variação de altura **0**, Variação de início **0**, Corte × energia **0**;
   - TINTA: Escrita = **Desligada** (off).
3. Play for at least 10 passes and record CIPHRA's output to a WAV file (in the DAW: bounce/render, or record the
   output to an audio track).
4. Listen: every pass should sound the same, with no gap and no doubled hit at the loop point.
5. Zip the WAV and attach it to the **Host report** form (GitHub accepts ZIP files in issues; a bare WAV is not accepted `[pending]`).
   Up to ~25 MB per file `[pending]`; 10 passes at 48 kHz fit. We run the analyzer (`tools/hosts/analisar_loop.py`)
   and reply in the issue.

## How to report

You need a (free) GitHub account. Write in English or Portuguese.

| What happened | Form |
|---|---|
| Something went wrong | [Bug](https://github.com/dobidu/ciphra/issues/new?template=bug.yml) |
| How it went in your DAW, even if everything worked | [Host report](https://github.com/dobidu/ciphra/issues/new?template=host.yml) |
| What you thought of the sound, the workflow, ideas | [Impressions](https://github.com/dobidu/ciphra/issues/new?template=impressao.yml) |

One issue per problem helps us follow up. Before opening one, check whether someone already reported the same thing in
the [issue list](https://github.com/dobidu/ciphra/issues): a 👍 or a comment with your system also helps.

## Privacy

Issues are public. Do not attach material under third-party rights (songs, other people's images) or personal data.
For testing, your own images and samples, or public-domain ones, are enough.

## Updating

When a new version comes out it appears under [Releases](https://github.com/dobidu/ciphra/releases), with the changes in
the [CHANGELOG](../../CHANGELOG.md). Click **Watch → Custom → Releases** at the top of the repository to be notified.
To update, follow "Update and uninstall" in the installation guide.
