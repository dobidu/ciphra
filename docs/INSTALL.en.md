# CIPHRA 0.9.0 (beta) — Installation

English · **[Português](INSTALAR.md)**

How to install CIPHRA from GitHub without compiling anything. *Translation of [`INSTALAR.md`](INSTALAR.md); the
Portuguese text is the reference.* The source for each path and menu is in `docs/FONTES.md` (section "Distribuição
pelo GitHub", verified 2026-12-27). Anything not yet checked on a real machine is marked `[pending]`.

## What is in the package

- **CIPHRA**: the instrument (the roll, the sound of the hits and the image written into the sound);
- **CIPHRA-Q**: MIDI only (the roll becomes notes to play another drum machine or sampler);
- the CIPHRA **Standalone** (an app, no DAW needed);
- the manuals (`USAGE.md`, `USAGE.en.md`), this guide in English and Portuguese, the tester guide, the license
  (`LICENSE.txt`, GPLv3) and the third-party licenses (`THIRD-PARTY-LICENSES.md` and the `licencas/` folder).

| System | Formats | Requirement |
|---|---|---|
| Windows | VST3, CLAP, Standalone | Windows 10 (1607) or 11, 64-bit |
| macOS | VST3, AU, CLAP, Standalone | macOS 11 or newer; Apple Silicon and Intel in the same package |
| Linux | VST3, CLAP, Standalone | x86_64, glibc 2.35 or newer (Ubuntu 22.04, Debian 12, Fedora 36 or newer) `[measured]` |

The Windows and macOS minimums follow JUCE 9.0.5 (JUCE README, "Deployment Targets"); macOS is pinned to 11.0 in
`scripts/empacotar.sh`. The Linux one comes from the distribution the CI builds on (Ubuntu 22.04): the highest glibc symbol required is
GLIBC_2.35 (`objdump -T` in the Release rehearsal log, run 52172331014).

## 1. Download and check

1. Open the **[Releases](https://github.com/dobidu/ciphra/releases)** page and, under the newest version, download the
   ZIP for your system and `SHA256SUMS.txt`.
2. (Optional, recommended) Check that the file arrived intact. The printed number must equal the line for your ZIP in
   `SHA256SUMS.txt`:
   - **Windows** (PowerShell): `Get-FileHash .\CIPHRA-0.9.0-beta.1-windows-x64.zip` (SHA-256 is the default;
     PowerShell prints uppercase, the file has lowercase: either is fine);
   - **macOS** (Terminal): `shasum -a 256 CIPHRA-0.9.0-beta.1-macos-universal.zip`;
   - **Linux**: `sha256sum -c SHA256SUMS.txt --ignore-missing` (prints `OK` on your ZIP's line).

## 2. Windows

### Unblock and extract

Windows marks files downloaded from the internet ("Mark of the Web"). Remove the mark from the ZIP **before**
extracting, so the extracted plugins do not inherit it:
- right-click the ZIP → **Properties** → tick **Unblock** → OK; or
- in PowerShell: `Unblock-File .\CIPHRA-0.9.0-beta.1-windows-x64.zip`.

Then right-click → **Extract All…**.

### Where to copy

Copy the whole `.vst3` folders (they are bundles: do not copy only the file inside) and the `.clap` files:

| Format | For all users (asks for administrator) | Only your user |
|---|---|---|
| VST3 | `C:\Program Files\Common Files\VST3\` | `%LOCALAPPDATA%\Programs\Common\VST3\` |
| CLAP | `C:\Program Files\Common Files\CLAP\` | `%LOCALAPPDATA%\Programs\Common\CLAP\` |

We recommend the all-users folder: it is the one every DAW scans by default. The VST3 paths come from Steinberg's
documentation ("Plug-in Locations"); the CLAP ones from CLAP's own default search (`include/clap/entry.h`).

The **Standalone** (`CIPHRA.exe`) can live in any folder, for example `C:\Program Files\CIPHRA\`.

### Standalone warning

The first time, Windows may warn that `CIPHRA.exe` comes from an unknown publisher, because the beta is not code-signed.
Click **More info → Run anyway**. `[pending]`: Microsoft describes the SmartScreen warning but not this button path;
it is the one described by third parties and will be checked in plan 06-05. The plugins (VST3, CLAP) do not go
through this warning: the DAW loads them.

## 3. macOS

### Extract

Double-click the ZIP (Archive Utility extracts it into a folder next to it).

### Where to copy

In the Finder, menu **Go → Go to Folder…** (⇧⌘G) and paste the path. The `~/Library` folder is hidden; this shortcut
opens it directly.

| Format | Only your user | For all users |
|---|---|---|
| VST3 | `~/Library/Audio/Plug-Ins/VST3/` | `/Library/Audio/Plug-Ins/VST3/` |
| AU (`.component`) | `~/Library/Audio/Plug-Ins/Components/` | `/Library/Audio/Plug-Ins/Components/` |
| CLAP | `~/Library/Audio/Plug-Ins/CLAP/` | `/Library/Audio/Plug-Ins/CLAP/` |

If the `VST3`, `Components` or `CLAP` folder does not exist, create it. The **Standalone** (`CIPHRA.app`) goes into
`Applications`.

### Allow the security prompt

The beta is not notarized by Apple (there is no Apple Developer account). The files only have an ad hoc signature, and
macOS blocks what came from the internet.

**Plugins** (`.vst3`, `.component`, `.clap`): after copying, open **Terminal** and run (it is safe to run the lines
for formats you did not copy; they only report that the file does not exist):

```bash
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/CIPHRA.vst3 ~/Library/Audio/Plug-Ins/VST3/CIPHRA-Q.vst3
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/CIPHRA.component ~/Library/Audio/Plug-Ins/Components/CIPHRA-Q.component
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/CLAP/CIPHRA.clap ~/Library/Audio/Plug-Ins/CLAP/CIPHRA-Q.clap
```

`[recommendation]`: the command removes the quarantine attribute that macOS puts on downloads and that Archive Utility
passes on to the extracted files. Apple does not document this case for plugins; checking it on a Mac is part of plan
06-05.

**Standalone** (`CIPHRA.app`): open it once; when the warning appears, go to **System Settings → Privacy & Security**,
scroll to the bottom and click **Open Anyway**, then confirm (it may ask for your password). Since macOS 15 (Sequoia),
Control-click → Open no longer works for this (Apple). The `xattr` above also works:
`xattr -dr com.apple.quarantine /Applications/CIPHRA.app`.

## 4. Linux

### Dependencies

CIPHRA uses libraries a desktop distribution already ships. The binary links directly only to fontconfig and freetype
(and the C++ standard library); the Standalone also to ALSA (`libasound.so.2`) `[measured]` (`ldd`, 06-06). X11
(`libX11.so.6`, `libXext.so.6`) is opened by JUCE when the window opens (`juce_XSymbols_linux.h`), so it does not show
in `ldd`. To check whether anything is missing, after copying:

```bash
ldd ~/.vst3/CIPHRA.vst3/Contents/x86_64-linux/CIPHRA.so | grep "not found"
```

No output = nothing missing. If a library shows up, install the package that contains it with your distribution's
package manager (`apt`, `dnf`, `pacman`). For the Standalone to use JACK, the JACK server must be running. The list
comes from JUCE ("Linux Dependencies") and from `ldd` in the Release log.

### Where to copy

| Format | Only your user | For all users |
|---|---|---|
| VST3 | `~/.vst3/` | `/usr/lib/vst3/` or `/usr/local/lib/vst3/` |
| CLAP | `~/.clap/` | `/usr/lib/clap/` |

```bash
mkdir -p ~/.vst3 ~/.clap
cp -r CIPHRA.vst3 CIPHRA-Q.vst3 ~/.vst3/
cp CIPHRA.clap CIPHRA-Q.clap ~/.clap/
```

The **Standalone** (`CIPHRA`) runs from any folder: `chmod +x CIPHRA && ./CIPHRA`.

## 5. Make your DAW find the plugin

Close and reopen the DAW, or ask it to scan for plugins again. The steps below come from the official manuals
(FONTES); menu names may change between versions.

### Ableton Live 12

**Settings** (Options menu on Windows, Live menu on Mac) → **Plug-Ins** tab → turn on **Use VST3 Plug-In System
Folders** (and, on Mac, **Use Audio Units**) → **Rescan**. Alt/Option + Rescan clears the cache and rescans
everything. Live does not load CLAP: use the VST3 (or the AU on Mac). CIPHRA shows up under Plug-Ins → CIPHRA.

### REAPER

**Options → Preferences** (on Mac, **REAPER → Settings**) → **Plug-ins → VST** → **Re-scan** (or **Clear cache and
re-scan**). For CLAP: **Plug-ins → LV2/CLAP** → re-scan (CLAP since REAPER 6.71). `[pending]`: steps read from
excerpts of the official guide, not the full page.

### Bitwig Studio 5

**Dashboard → Settings → Locations → Plug-in Locations**: check that the folder you copied to is in the list. Bitwig
loads CLAP and VST3 (there is a "Prefer CLAP over VST" option). `[pending]`: the official guide does not describe the
rescan button; restarting Bitwig is enough.

### FL Studio

**Options → Manage plugins** (Plugin manager) → tick **Verify plugins** → **Find installed plugins** (in some versions,
"Find more plugins"). CLAP since FL Studio 2024.1. CIPHRA is a generator (instrument) and CIPHRA-Q an effect with MIDI
output. On an Apple Silicon Mac, the scan applies to the mode FL is running in (native or Rosetta).

### Cubase

**Studio → VST Plug-in Manager** → **Rescan All** in the toolbar (in Cubase 15 the button is "Scan for new and blocked
plug-ins"; Shift + click rescans everything). If CIPHRA is in the blocked list, re-enable it there. Cubase only loads
VST3.

### Logic Pro and GarageBand

Use the AU (`.component`). In Logic: **Logic Pro → Settings → Plug-in Manager**; if CIPHRA shows "failed validation",
select it and click **Reset & Rescan Selection**. If that does not help: **Full Audio Unit Reset** and restart Logic.
In Terminal, `killall -9 AudioComponentRegistrar` forces macOS to reread the AU list. GarageBand has no Plug-in
Manager: copy the `.component`, run the `killall` above and restart GarageBand `[pending]`.

## 6. Update and uninstall

- **Update:** download the new Release and copy over (delete the old `.vst3`/`.component`/`.clap` folder first, so
  files do not mix). On macOS, repeat the `xattr`. Saved sessions open in the new version; if one does not, report it
  as a bug.
- **Uninstall:** delete `CIPHRA.vst3`, `CIPHRA-Q.vst3`, `CIPHRA.clap`, `CIPHRA-Q.clap` (and on Mac `CIPHRA.component`,
  `CIPHRA-Q.component`) from the folders in step 2, 3 or 4, and the Standalone. CIPHRA writes nothing outside those
  folders except the Standalone's audio settings, handled by JUCE `[pending]`.

## 7. Common problems

| Symptom | What to try |
|---|---|
| The plugin does not show up in the DAW | Check the folder (steps 2–4) and that you copied the whole `.vst3` folder; rescan (step 5); check that the DAW is 64-bit |
| macOS: "cannot be opened" or "is damaged" | Run the `xattr` from step 3 and reopen the DAW |
| macOS: the AU does not show up or fails validation | `killall -9 AudioComponentRegistrar`; in Logic, Reset & Rescan; in Terminal, `auval -v aumu Cphr Lavd` (CIPHRA) or `auval -v aumi CphQ Lavd` (CIPHRA-Q) shows the error |
| Windows: the DAW does not load the plugin | Unblock the ZIP and extract again (step 2) |
| Linux: the plugin does not load | Run the `ldd` from step 4 |
| No sound | Play a note (the default trigger is Nota); check Output in the header and Bypass; in the Standalone, Options → Audio/MIDI Settings |
| High CPU | The CPU indicator is in the header; increase the DAW's audio buffer and say in the report which buffer and rate you used |
| You can hear the ink | Expected in the beta (see below) |

## Known beta limits

- **Standalone without MIDI out**: use the VST3/AU/CLAP in a host to send the hits as notes.
- **The ink in the default Substituição mode is audible** over the carrier. It stays hidden from the eyes, in an
  ordinary spectrogram, but not from the ears. Recalibration comes after the beta.
- **The CHAVE is defined at 48 kHz.** At other rates the image is still written, but the meter's Margem and the LUPA
  on a file require 48 kHz.
- **No code signing** on macOS and Windows.
- Export as WAV or FLAC. MP3 and AAC at 128k lower readability only slightly `[measured]` (USAGE, "For the work to
  survive").

## How to report a problem

Open an issue with the right form (needs a GitHub account), in English or Portuguese:
- [Bug](https://github.com/dobidu/ciphra/issues/new?template=bug.yml) — crash, strange noise, lost settings;
- [Host report](https://github.com/dobidu/ciphra/issues/new?template=host.yml) — how it went in your DAW;
- [Impressions](https://github.com/dobidu/ciphra/issues/new?template=impressao.yml) — sound, workflow, ideas.

Give the system and DAW with versions, the format (VST3, AU, CLAP or Standalone) and the steps. For crashes, attach the
system crash report. The CIPHRA version is shown in the ☰ menu → About (Sobre). The tester guide
([TESTER-GUIDE.en.md](beta/TESTER-GUIDE.en.md)) says what is worth testing.
