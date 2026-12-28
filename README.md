# Midnight Zero

An eight-operator FM synthesizer and an FM drum machine, behind one night-drive faceplate.
VST3 and Standalone for Windows and Linux. Free and open source.

**[Download](https://github.com/LexLongcoding/MidnightZero/releases/latest)** · **[User manual (PDF)](docs/MidnightZero-User-Manual.pdf)** · **[More plugins](https://lexlongcoding.github.io)**

![The OPERATORS page](docs/images/1-operators.png)

## Synth
- **Loads DX7 patches.** Drag .syx banks or single voices onto the window, or send a dump from the hardware.
- Eight operators, 56 algorithms (1-32 are the DX7's), eight waveforms. Drag between operators to patch them freely.
- 250 patches: e-pianos, basses, brass, bells and strings, plus pads, leads, synthwave, darkwave, cyberwave and cinematic sounds.
- Analog-style filters that switch off completely; unison; mono, legato and poly.
- A 16-step arpeggiator with a level for every step.
- Two LFOs, a pitch envelope and six modulation connections.

## Drums
- 62 kits and 168 drum voices. Load any voice on any pad, edit it, and save your own.
- Follows the General MIDI drum map, so drum .mid files play as they should. Drop one on the window.
- Pad view, rack view and a step sequencer: 16 patterns of up to 64 steps with rolls, probability, swing and song mode.

![The PADS page](docs/images/7-pads.png)
![The SEQUENCER page](docs/images/9-sequencer.png)

Each side has its own chorus, phaser, delay and reverb.

## Building
You need CMake 3.22 or later and a C++17 compiler. JUCE 8.0.9 is downloaded for you.

    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release --parallel

On Linux, install the packages listed in `.github/workflows/build.yml` first. The plugins end up in `build/MidnightZero_artefacts/Release`.

**Tests and screenshots:** add `-DMZ_BUILD_TESTS=ON`, then run `MidnightZeroTests shots`. It plays every patch and kit, checks DX7 loading, MIDI files, saving and the arpeggiator, and takes a picture of every page.

**Presets** are written in `tools/*.py`. `tools/build_presets.py` renders them, matches their loudness and writes the `Source/Factory*.inc` files.

**Releasing:** change `VERSION` and `docs/RELEASE-NOTES.md`, then push to `main`. If the build passes its tests and a Microsoft Defender scan, GitHub publishes that version by itself.

## License
Copyright (C) 2026 LexLongcoding. Licensed under the [GNU AGPL v3.0 or later](LICENSE).
Third-party components are listed in [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md).

DX7 is a trademark of Yamaha Corporation, which is not affiliated with this project.
