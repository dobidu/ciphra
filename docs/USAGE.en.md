# CIPHRA — Usage (beta manual, v1.1 · CIPHRA 0.9.0)

English · **[Português](USAGE.md)**

*Translation of [`USAGE.md`](USAGE.md); the Portuguese text is the reference. The interface names (QUEDA, GOLPE,
TINTA, CHAVE, LUPA...) are kept as they appear on screen: see the [Glossary](#glossary).*

> **Beta 0.9.0, pre-release.** CIPHRA 0.9.0 includes:
> - the whole chain (QUEDA, GOLPE, TINTA) with 42 automatable parameters;
> - VST3, AU (macOS), CLAP and Standalone formats (CLAP passed clap-validator);
> - MIDI out (in VST3, AU and CLAP), sidechain as carrier, and ink timing;
> - state saved with the session;
> - its own editor, in the Fósforo and Caderno themes;
> - the LUPA, live and on a file, and Export reveal;
> - image and sample loading and 7 factory presets.
>
> Installation and beta limits: [`INSTALL.en.md`](INSTALL.en.md). Parameter IDs and ranges: [`PARAMS.md`](PARAMS.md)
> (Portuguese). With nothing loaded, the plugin uses the built-in `rosto64` image and test sample.

## In one sentence
Play a note (or let the transport play): a body falls and bounces, and each bounce becomes a hit. The sound of the hits carries an image that only shows up in a spectrogram with a 16384-point window.

## First sound
1. **In a DAW:** create an instrument track with CIPHRA (or put CIPHRA-Q before your sampler, see "CIPHRA-Q").
   **Without a DAW:** open the Standalone (`CIPHRA.exe`, `CIPHRA.app` or `CIPHRA`); in the **Options** button →
   **Audio/MIDI Settings**, choose the audio output and the MIDI input (a MIDI keyboard). The Standalone plays from MIDI
   notes; without a MIDI keyboard, use the plugin in a DAW.
2. Play a note: a roll starts (default trigger = Nota, "note"). With the trigger on Transporte, a roll starts by itself
   every bar while the DAW plays.
3. Change presets in the header (see "Presets").
4. Click the CHAVE indicator in the header: the LUPA jumps to N = 16384 with Enquadrar ("frame"), and the default image
   shows up after a few seconds of rolls playing (see "The LUPA").

## Basic flow
1. **GOLPE:** load a short snare or hat sample (up to 2.73 s at 48 kHz), or turn the voice off and use MIDI out with your own sampler.
   - The sample is prepared in per-octave levels so it plays in tune without audible aliasing.
   - Each hit varies slightly in pitch (`golpe.var_cents`), start and cutoff, always the same for the same seed.
2. **QUEDA:** set **Duração** (duration, 1 bar) and **Restituição** (restitution: 0.8 = classic roll; 0.95 = long, dense roll).
   - **Peso** (weight) changes the energy of the hits (velocity and brightness), not the timing.
3. **Quantização:** 0 = pure physics; 0.7 = near-swing; 1 = grid. Hits closer than **Piso de intervalo** (minimum interval, 3 ms) merge.
4. **Inverter:** the roll accelerates and ends on the target beat.
5. **Caos surface** (the window on Caos: [`img/editor_caos.png`](img/editor_caos.png)): the ball bounces in a box whose floor is the image (**MESA**).
   - Bright columns are a high floor and a lively bounce; dark ones a low floor and a dead hit (`queda.mesa_amp`, `queda.mesa_beta`).
   - **Deriva** (drift) gives the sideways push; **Zonas** (zones) split the width to choose variations.
   - The same seed and image always give the same roll.
6. **TINTA:** load the image (PNG or JPG; converted to grayscale with 64, 96 or 128 rows and up to 1024 columns, see "Loading an image"). The default is **Substituição** (substitution), from 3000 Hz, at 2 columns/s: a 64-column image takes 32 s.
7. **Where the image sits in time:** see "Ink timing" below.
8. **LUPA:** with N = 1024 you see the roll; with N = 16384 (the CHAVE) and **↕ Enquadrar** the image appears. See "The LUPA" below; `docs/img/revelacao_lupa.png` shows the sequence.

## Ink timing (`tinta.inicio`, `tinta.loop`)
- **With the host transport playing,** the image is locked to the timeline. Column 0 starts at bar `tinta.inicio`, using the host's time signature. The same timeline position always gives the same column, so a render equals playback.
- **Outside the image** (before `tinta.inicio`, or after the last column with `tinta.loop` off), the sound comes out **without ink**, identical to the input, with a 50 ms transition.
- **`tinta.loop`:** the image repeats; the last column crossfades into the first with a raised cosine.
- **Stopped or no host:** internal clock since the plugin was prepared. In that case `tinta.inicio` does not apply.
- **Changing Colunas/s (columns per second):**
  - with a host, the image jumps to the new position, with a transition;
  - without a host, it speeds up or slows down without jumping.
- **Host jumps** (loop, relocate) and **changing the CHAVE or the band B:** the ink fades out in 25 ms, the change happens with it at zero, and it comes back in 25 ms, without clicks.
- **Limit:** if the BPM changes inside the image's span, the position uses each block's BPM. It is exact with a constant BPM.
- `docs/img/tempo.png` shows the image starting at bar 3 and repeating.

## Writing modes (`tinta.modo`)

| Mode | What it does | When to use |
|---|---|---|
| **Substituição** (default) | Removes the CHAVE lines from the carrier (4 Hz band-passes) and puts the ink back in their place, at the same energy | Best measured visual compromise: readable with the CHAVE (ρ₁ ≈ 0.81) and hidden in an ordinary spectrogram (ρ₂ ≈ 0.37). **It is audible** `[measured]`: the ~3.0–3.8 kHz band loses the attacks of the hits; a masking model and a blind listening test (16/16) agree |
| **Entalhe** (notch) | Only removes energy at the lines: the image appears dark over the roll | When nothing may be added; not very readable (ρ₁ ≈ 0.54 over 16 s, c = 2) |
| **Positivo** (positive) | Adds the ink; its level follows the carrier in the band (**VÉU**, SMR in dB) | To show the image clearly; with a high SMR it becomes audible |
| **Desligada** (off) | No ink | — |

- **Changing mode:** 50 ms crossfade, no click. Between Entalhe and Substituição the change is continuous. Coming from Positivo or Desligada, the filters take ~200 ms to settle.
- **PINCEL** (Positivo only): with p = 0 the ink follows the slow average level of the roll (0.1 Hz); with p = 1 it follows each roll.
  - After silence, p = 0 takes a few seconds to reach the level.

## For the work to survive
- **Format:** export as WAV or FLAC, lossless. `[measured]` in the plugin (Padrão preset, 32 s): ρ₁ 0.86 in the render; MP3 128k lowers it to 0.85 and AAC 128k to 0.85 (drops of 0.007 and 0.012; the target is ≤ 0.05). The image survives, but FLAC remains the reference medium.
- **No resampling or time-stretch afterwards:** the lines are defined in Hz and the 11.72 Hz spacing is the CHAVE.
- **Compressor, limiter and EQ after CIPHRA:** effect on the ink **[pending]**, to be measured. A narrow notch in the band removes the lines it hits.
- **No strong feedback:** do not route CIPHRA's output back into its own input with a gain above −3 dB (a send with feedback). Substituição diverges in that loop `[measured]`. If it happens, a safety guard mutes the block and resets the ink when the output goes above +18 dBFS: you hear dropouts, not a blast. With the loop at −3 dB or less it is stable.
- **Sidechain as carrier:** connect the "Sidechain" input bus in the host and set `tinta.portador` to Sidechain. The image is written into the audio arriving on the sidechain, and the internal voice is muted (the hits still go to MIDI out). In Ambos ("both"), voice and sidechain are summed. With the sidechain disconnected, the Sidechain carrier is silent.
- **MIDI out:** each hit becomes a note-on and a note-off on the next sample ("one-shot"). Hits from the Transporte trigger use note 36 (C1); without a host BPM, 120. **The Standalone has no MIDI out**: to send the hits as notes, use the VST3, AU or CLAP in a host.
- **State:** the session stores all parameters, the image and the user's sample losslessly (compressed float32). Reloading gives the same output, sample for sample.

## The window

![The CIPHRA window with numbered areas](img/editor_anotado.png)

1 preset · 2 CHAVE indicator · 3 Output, MIDI out, CPU and Bypass · 4 ☰ menu · 5 QUEDA · 6 GOLPE · 7 ROLO ·
8 LUPA · 9 meters · 10 TINTA

- **Header:** CHAVE indicator (N1 and δ; dashed with ⚠ when the combination is not viable), Output gain, MIDI out, CPU (share of the block time; ⚠ above 70 %), Bypass, the factory **preset** selector (see "Presets") and the menu (Fósforo/Caderno theme, About).
- **QUEDA, GOLPE, TINTA:** the main controls; **Avançado ▸** (advanced) opens the rest of the section's parameters (all 42 are one click away). On the Caos surface, Deriva, Relevo da mesa and Mesa → restituição appear.
- **ROLO:** the body's trajectory in the current roll, the hits and the timeline on the grid; the four squares show how many rolls are sounding. With the transport stopped, the last roll stays dimmed under the notice.
- **Meters** (under the LUPA): Legibilidade (readability, ρ with the CHAVE), Ocultação (concealment, ρ in an ordinary window) and Margem (masking margin, p5 in dB and % of disturbed frames; ⚠ if there are any). They show "—" with the reason: "medindo" (measuring) during the first 8 s and after changing the CHAVE, "sem coluna da imagem" outside the image, "só a 48 kHz" for the Margem.
- **Non-viable CHAVE:** the TINTA is suspended, and the panel offers a one-click fix (N1 = 16384) or opening Avançado.
- **Keyboard:** Tab goes header → QUEDA → GOLPE → LUPA → TINTA (the ROLO takes no focus); on knobs, arrows ±1 step, Page Up/Down ±10, Home/End to the limits; double-click returns to the default; clicking a field's value lets you type the number. Shift while dragging = fine adjustment.
- **Theme:** saved with the session; not automatable.

## The LUPA

![LUPA: 1024, 4096, the CHAVE, Enquadrar, Normalizar por fileira](img/revelacao_lupa.png)

*Left to right: N = 1024 and 4096 (only the roll), the CHAVE (the TINTA band lights up), Enquadrar and Normalizar por
fileira (the image appears).*

- **N:** 1024, 4096, the CHAVE (N1; labelled "CHAVE") and 32768. With an ordinary N the roll is in front and the image disappears ("FORA DE FOCO", out of focus); with the CHAVE it appears. Clicking the CHAVE indicator in the header goes straight to N1 with Enquadrar, and the indicator becomes "active".
- **↕ Enquadrar** (only with N ≥ N1): shows only the TINTA band (f_lo − δ to f_hi + δ) for the duration of the image (columns ÷ columns/s), up to 64 s; beyond that a notice appears and the view shows the last 64 s.
- **Contraste:** how many dB below the strongest point of the view still show (−120 to −12 dB); the rest is dark. To read the framed image, −18 to −30 dB is usually enough.
- **Normalizar por fileira** (normalize per row): subtracts from each frequency its median over time, erasing the carrier's "floor".
- **Readout:** Δt and Δf of the window; **nesta lente** ("in this lens") is the Legibilidade with the N you are looking at (over the last 8 s); with N = N1 it is the same number as the Legibilidade meter.
- **Keyboard** (with focus on the spectrum): ←/→ change N, E toggles Enquadrar, F toggles Normalizar, ↑/↓ change the Contraste by 6 dB. The mouse wheel also steps through the N values.
- The view (N, Enquadrar, Contraste, Normalizar) is saved with the session, outside automation.
- Audio and MIDI out do not change with the LUPA open: it only reads a copy of the output.

## Export reveal and open a file
- **Exportar revelação…** (☰ menu): saves the current view as an 8-bit grayscale PNG, one pixel per bin and frame, with N, fs, Contraste, normalization, the CHAVE and the excerpt's ρ₁/ρ₂ in the metadata (tEXt chunks; read with `exiftool` or `pngcheck -t`).
- **Abrir arquivo na LUPA…** (☰ menu) or **dropping** a WAV/FLAC on the LUPA: shows the whole file (up to 64 s) in the view, with the Legibilidade computed on it. Reading runs in the background; **◂ ao vivo** ("live") goes back.
- **48 kHz only:** the CHAVE is defined at 48 kHz, so files at other rates are refused with "A CHAVE vale a 48 kHz: reamostre o arquivo" (resample the file). 16- or 24-bit integer or float32 WAV and FLAC; stereo becomes the average of the channels.

## Loading an image (TINTA)

![Loading: crop, image too large, too many columns, weak carrier, sample loaded](img/cargas.png)

- **Drag** a PNG or JPG onto the image zone in the TINTA panel, or use **Escolher arquivo…** (choose file). While dragging, the zone shows "Solte para escrever" (drop to write) with the name and size.
- The image becomes grayscale using Rec. 709 luminance (Y = 0.2126 R + 0.7152 G + 0.0722 B, on the file's values; transparency = black). The bottom row of the image goes to the lowest frequency.
- **Crop:** choose 64, 96 or 128 rows; the columns follow the aspect ratio (C = width × rows ÷ height, up to 1024). The frame shows the columns, the band (f₀–f_{R−1}) and the duration (C ÷ columns/s). **Escrever** (write) replaces the image and sets `tinta.linhas` to the chosen rows; **Cancelar** (or Esc) changes nothing.
- **Image too large** (longest side over 2048 px): **Reduzir para 128 × C** (reduce) or Cancel.
- **Too many columns** (with 64 rows it would exceed 1024 columns, e.g. panoramas): **Recortar em 1024 colunas** (crop to 1024 columns, the start of the image), **Usar R fileiras** (use fewer rows, if 16 or more still fit) or Cancel.
- File that does not open: the reason appears in the zone, and the current image stays.
- The loaded image (already reduced) and the file name are saved with the session; the original file is no longer read.

## Loading a sample (GOLPE)
- **Drag** a WAV, AIFF or FLAC onto the sample zone in the GOLPE panel, or use **Escolher…**. Stereo becomes the average of the channels; any sample rate works (the sample plays at its original pitch; checked at 44.1 and 96 kHz).
- **Up to 2.73 s** (2¹⁷ samples at the file's rate; 2.97 s at 44.1 kHz). Longer: **Usar os X s iniciais** (use the first X s) or Cancel.
- **Energy in the TINTA band:** the line under the zone says how much of the sample's energy falls in the image band (f_lo − δ/2 to f_{R−1} + δ/2). Below 2 % the warning "imagem fraca" (weak image) appears: the TINTA only writes where the carrier has energy. **Manter** (keep) loads it anyway (the ⚠ stays on the line until you change it); **Trocar amostra** (change sample) opens another file. The value is recomputed when the CHAVE or the rows change.
- The sample and its name are saved with the session.

## Presets
- The selector in the header (and the host's program list) has 7 factory presets. A preset resets the parameters it does not list to their defaults (Bypass stays as it is) and goes back to the default image and sample. To keep your own settings, save the session or use your host's presets: there is no CIPHRA preset file.
- Peak and ρ measured on 10 s of render (one note every 0.5 s, vel 127, internal GOLPE carrier, `rosto64` image), meter on the window of the last 8 s. ρ₁ = Legibilidade (with the CHAVE), ρ₂ = Ocultação (ordinary N). `[measured]`

| Preset | What changes | Peak (dBFS) | ρ₁ | ρ₂ |
|---|---|---|---|---|
| Padrão | everything at default (Substituição) | −3.6 | 0.84 | 0.51 |
| Positivo lento | Positivo, 1 column/s | −4.0 | 0.44 | 0.65 |
| Entalhe | Entalhe | −3.9 | −0.55 | −0.31 |
| Positivo | Positivo, the rest at default (VÉU −12 dB) | −3.9 | 0.37 | 0.52 |
| Pincel | Positivo, PINCEL 0.7 | −3.9 | 0.37 | 0.57 |
| Caos na mesa | Caos, Relevo da mesa 0.3, Mesa → restituição 0.5 | −3.8 | 0.75 | 0.35 |
| Rolo invertido | Inverter, quantization 0.7, 1/16 grid | −6.2 | 0.85 | 0.53 |

- Reading: in Entalhe the image comes out as a negative (ρ < 0 against the positive image). In Positivo the image also shows without the CHAVE (high ρ₂); concealment belongs to Substituição. A VÉU below the default (−12 dB) puts the writing under the carrier: at −18 dB ρ₁ drops to 0.12 and at −24 dB to 0.04 in this window `[measured]`.

## CIPHRA-Q (MIDI only)
CIPHRA-Q is QUEDA without sound: the physical roll becomes MIDI notes to play any drum machine or sampler.
- **Installation:** VST3 (shows up as an effect with MIDI out) and CLAP (note-effect category); on macOS, also AU MIDI FX.
- **Routing:** put CIPHRA-Q before the sampler and send it notes (Nota trigger) or let the transport play (Transporte trigger, note 36).
- **Parameters:** the same as QUEDA, plus MIDI out, Bypass and Fileiras R (rows). Fileiras R sets the vertical resolution of the MESA on the Caos surface; the MESA uses the default image.
- **Bypass:** notes that were sounding get a note-off; none is left hanging.
- **Same as CIPHRA:** with the same parameters, CIPHRA-Q sends the same notes as CIPHRA's MIDI out.
- **Window:** QUEDA and ROLO (with the MIDI velocity of each hit); the other parameters, including Fileiras R, are under Avançado.

## Hidden from the eyes, not from the ears
Ocultação (ρ₂) only measures the ordinary spectrogram. In the default mode the ink changes the timbre of the band it occupies, and an attentive listener can tell the result from the original carrier. Recalibrating to reduce this is planned after the beta.

## What the CHAVE is not
It is not encryption: anyone who tries long windows will find the image. It is a craft secret, in the spirit of the B-side "Equation".

## Glossary
The names below appear in the interface and are the same in every language (`docs/VOCABULARIO.md`).

| Name | What it is |
|---|---|
| QUEDA ("fall") | The body that falls and bounces; it generates the roll (timing and intensity of the hits) |
| GOLPE ("hit") | The sound of each bounce: the internal voice that plays the sample |
| TINTA ("ink") | The image written in fine spectral lines into the sound |
| CHAVE ("key") | The analysis window (N1 = 16384 at 48 kHz) that resolves the lines and reveals the image |
| LUPA ("loupe") | The window's spectrogram, live or on a file |
| MESA ("table") | The image used as the floor the body bounces on (Caos surface) |
| PINCEL ("brush") | The roll driving the ink level (Positivo mode) |
| VÉU ("veil") | The ink level relative to the carrier (Positivo mode) |
| FUNDIÇÃO ("foundry") | The thread that prepares molds, images and samples away from the audio |
| Legibilidade / Ocultação | Readability ρ₁ (image with the CHAVE) and concealment ρ₂ (image in an ordinary spectrogram) |
| Margem | Masking margin: how far the ink goes above the audibility threshold |
