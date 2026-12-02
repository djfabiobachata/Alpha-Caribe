# Alpha Caribe

**A channel strip for Salsa, Bachata and Merengue.** Select the genre and the instrument on your track. Alpha Caribe then loads a recommended **Compressor → EQ → Saturation** chain, and its **Mix Advisor** shows where that instrument belongs in your mix: fader level and pan position.

![Alpha Caribe](docs/screenshot.png)

- **Formats:** VST3 (macOS + Windows), AU (macOS)
- **Platforms:** macOS 10.13+ (Universal: Apple Silicon + Intel), Windows 10/11 x64
- **Hosts:** FL Studio, Ableton Live, Logic Pro, Cubase, Studio One, Reaper, Bitwig, plus video editors: DaVinci Resolve (Fairlight), Premiere Pro, Final Cut Pro (AU), Vegas Pro
- **Channels:** mono and stereo

## Download

Get the latest installers from the [Releases page](https://github.com/djfabiobachata/Alpha-Caribe/releases/latest).

| | Installer | Manual |
|---|---|---|
| **macOS** | `Alpha-Caribe-vX-macOS.pkg`: right-click → *Open* | `.zip`: copy the `.vst3` to `/Library/Audio/Plug-Ins/VST3` and the `.component` to `/Library/Audio/Plug-Ins/Components` |
| **Windows** | `Alpha-Caribe-vX-Windows-Setup.exe` | `.zip`: copy the `Alpha Caribe.vst3` folder to `C:\Program Files\Common Files\VST3` |

The builds are **not code-signed**. On macOS, if you install from the zip, remove the quarantine flag:

```bash
sudo xattr -dr com.apple.quarantine "/Library/Audio/Plug-Ins/VST3/Alpha Caribe.vst3"
sudo xattr -dr com.apple.quarantine "/Library/Audio/Plug-Ins/Components/Alpha Caribe.component"
```

On Windows, if SmartScreen appears, click *More info → Run anyway*.

## How it works

The signal flows through four modules, always in this order:

| # | Module | Controls |
|---|---|---|
| 01 | **Compressor** | Threshold, Ratio, Attack, Release, Makeup, Mix (parallel compression), gain-reduction VU meter |
| 02 | **Equalizer** | HPF (24 dB/oct), Low shelf, two bell bands with Q, High shelf, LPF (12 dB/oct), live curve |
| 03 | **Saturation** | Tape / Tube / Clip, Drive, Mix. Runs at 2× oversampling and is level-compensated, so more drive does not simply mean louder |
| 04 | **Mix Advisor** | Stage map plus readout: recommended level (relative to the lead vocal), pan, mono/stereo width and a short tip |

Global controls: **Input** and **Output** gain with meters, a **Bypass** button (latency-compensated and click-free; it is also linked to your DAW's bypass), and an **ON** switch for each module.

> Alpha Caribe never changes your track's volume or pan. The Mix Advisor only tells you where to set them, and you set them on your DAW mixer.

### Workflow

1. Insert Alpha Caribe on a track.
2. Choose the **Genre** (Salsa / Bachata / Merengue) and the **Instrument**. The recommended settings load instantly. The list shows the genre's core instruments first and all others under *OTHER*.
3. Set **Input** so the input meter peaks inside the highlighted zone, between **-12 and -6 dBFS**. The compressor thresholds are tuned for this level.
4. Adjust any knob to taste. Double-clicking a knob resets it to its default value, and **RECALL** reloads the recommended settings for the current selection.
5. Use the **Mix Advisor** to set your DAW fader and pan.

Your settings are saved with the project, and reopening a session never overwrites them with the preset.

### Instruments

| Salsa | Bachata | Merengue |
|---|---|---|
| Lead Vocal, Coro, Piano (montuno), Electric Bass, Baby Bass, Congas, Bongo, Campana, Timbales, Clave, Maracas, Güiro, Trumpets, Trombones, Saxophones, Flute, Violins, Tres/Cuatro, Keys/Pads, Drum Kit, Electric Guitar | Lead Vocal, Coro, Requinto, Segunda, Electric Bass, Bongo, Campana, Güira, Keys/Pads, Strings, Saxophone, 808, Electric Guitar, Piano, Congas | Lead Vocal, Coro, Tambora, Güira, Accordion, Saxophones, Trumpets, Trombones, Piano, Electric Bass, Congas, Keys/Synth, Drum Kit, Electric Guitar, 808 |

Every one of the 27 instruments can be selected in any genre. An instrument outside the genre's core list gets a generic "color layer" placement.

## Performance

The plugin was built to stay smooth in FL Studio and in video editors:

- **DSP:** about 0.8 % of one CPU core per stereo instance at 48 kHz. Latency is 4 samples and is reported to the host. The processing allocates no memory and takes no locks on the audio thread.
- **GUI:** the static artwork is rendered once into an image cache at the screen's real pixel density. Afterwards, only the parts that change are repainted: meters at 30 fps, a knob while it moves, the EQ curve only when a band changes. There are no spectrum analyzers and no continuous full-window repaints, so the interface does not stutter or slow down the host. A full repaint takes about 5 ms, and a meter update takes less than 0.05 ms (software renderer).
- **Resizable:** drag the bottom-right corner to resize from 60 % to 160 %. The size is saved with the project.

## Build from source

Requirements: CMake ≥ 3.22, a C++17 compiler (Xcode 14+ / Visual Studio 2022). JUCE 8 is downloaded automatically.

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release            # macOS universal: add -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
cmake --build build --config Release
```

The plugins are created in `build/AlphaCaribe_artefacts/Release/`.

The test suite (Linux) checks DSP output, bypass, state handling and GUI paint timing:

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release -DALPHA_BUILD_TESTS=ON
cmake --build build --target AlphaCaribeTests AlphaCaribeHostTest
xvfb-run -a build/AlphaCaribeTests_artefacts/Release/AlphaCaribeTests
```

### Releases

GitHub Actions builds every push on macOS, Windows and Linux, and validates the plugins with [pluginval](https://github.com/Tracktion/pluginval) and `auval`. Releases are automatic: bump `VERSION` in `CMakeLists.txt` (e.g. `1.0.1`) and push to `main`. Once every platform builds and validates, a `v1.0.1` GitHub Release with the installers is published. Pushing a `v*` tag works too.

## Project layout

```
Source/
  PluginProcessor.*      audio engine, parameters, state, preset loading
  InstrumentData.*       genre × instrument presets and mix-placement knowledge base
  dsp/                   compressor, biquad EQ, waveshapers
  gui/                   editor, look & feel, widgets (meters, EQ curve, stage map)
packaging/               installers, install notes, release notes
tests/                   offline test harness + VST3 host test
```

## Credits & licenses

- Built with [JUCE](https://juce.com) 8.
- Fonts: Anton, Fira Sans and Anonymous Pro, all under the SIL Open Font License (see `Resources/fonts/`).
