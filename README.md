# Monza

Two software synthesizers (VST3 and Standalone) inspired by the classic British analogue synths of the early 1970s:
**Monza VCS3** (patch-matrix semi-modular, three oscillators, filter, ring modulator, spring reverb, joystick)
and **Monza AKS** (the same engine plus the touch keyboard and 256-step sequencer).

The sound comes from a circuit-level model written from the public schematics and manuals:
a 16x16 resistive patch matrix, exponential oscillators with a real 0.32 V/octave scale, a feedback filter,
an envelope shaper and a spring-reverb model. The panels are drawn in vector and are not copies of any photograph.

> **Pre-release (v0.1.x).** Presets, fine tuning and CPU optimisation are still to come.
> This project is an independent tribute. It is **not affiliated with, endorsed by or derived from any manufacturer**,
> and uses no manufacturer name, logo or sample.

## Install

### macOS (Apple Silicon)
1. Download `monza-macos-arm64.zip` from the latest Release and unzip it.
2. In Terminal (adjust the folder if you unzipped elsewhere):
   ```bash
   cd /Library/Audio/Plug-Ins/VST3
   sudo cp -R ~/Downloads/monza-macos-arm64/*.vst3 .
   sudo xattr -dr com.apple.quarantine "Monza AKS.vst3" "Monza VCS3.vst3"
   sudo codesign --force --deep -s - "Monza AKS.vst3"
   sudo codesign --force --deep -s - "Monza VCS3.vst3"
   ```
   The plugins are not signed by Apple, so macOS blocks them until you run the `xattr` and `codesign` lines above.
3. Quit and reopen your DAW and rescan plugins.

### Windows
Download `monza-windows.zip`, unzip it and copy the `.vst3` folders to `C:\Program Files\Common Files\VST3`.

## Using it
- Click the matrix to place pins; each plugin has its own control values.
- Send MIDI to play the voice (middle C = 0 V on the pitch line). Both plugins have a stereo Sidechain input that feeds the two input channels.
- The AKS key cover has the keyboard and sequencer (Record, Play, Stop, Random, transpositions); the keyboard can be folded away.

## Building
C++17, CMake and JUCE 8.0.4 (fetched automatically). See `.github/workflows/build.yml` for the exact commands.

## Licence
GNU Affero General Public Licence v3.0 (see `LICENSE`). JUCE is used under its AGPLv3 option.

---

### Português
Dois sintetizadores (VST3 e Standalone) inspirados nos sintetizadores analógicos britânicos do início dos anos 1970:
**Monza VCS3** e **Monza AKS** (o mesmo motor, mais teclado e sequenciador de 256 passos).
Projeto independente, sem afiliação com nenhum fabricante. No macOS, siga os comandos de instalação acima:
o plugin não é assinado pela Apple.
