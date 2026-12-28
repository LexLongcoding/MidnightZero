**Midnight Zero** is an eight-operator FM synthesizer and an FM drum machine behind one night-drive faceplate. Free and open source (AGPL-3.0-or-later).

![Midnight Zero](https://raw.githubusercontent.com/LexLongcoding/MidnightZero/main/docs/images/1-operators.png)

## Changed in 1.1.1
- The Windows plugin and the Windows standalone app are now separate downloads
- Rebuilt for Windows, because Microsoft Defender wrongly flagged 1.1.0

## New in 1.1.0
- **LINK button on the envelope:** all eight operators share one curve and move together

## Fixed in 1.0.1
- Fixed a fault in how the plugin shut down that could stop Cubase (or another DAW) from closing
- Open menus and save dialogs now close with the plugin window
- The window redraws less often, which is easier on the DAW

## What's inside
- **Loads DX7 patches:** drag in .syx banks or single voices, or receive a dump from the hardware
- **250 synth patches:** classic e-pianos, basses, brass and bells, plus pads, leads, synthwave, darkwave, cyberwave and cinematic sounds
- **Eight operators, 56 algorithms** (1-32 are the DX7's), and free patching by dragging cables between operators
- **Analog-style filters** you can switch off, a 16-step arpeggiator, two LFOs and a modulation list
- **Drum mode:** 62 kits and 168 drum voices. Any voice goes on any pad, and you can save your own
- **Plays General MIDI drum files**, and turns them into sequencer patterns
- **Pad, rack and step-sequencer views**, with 16 patterns of up to 64 steps
- **Effects:** chorus, ensemble, flanger, phaser, delay, shimmer reverb and a vintage converter

## Downloads
| File | What |
|---|---|
| `MidnightZero-*-Windows-x64-VST3.zip` | Windows 64-bit: **VST3** plugin |
| `MidnightZero-*-Windows-x64-Standalone.zip` | Windows 64-bit: **Standalone** app |
| `MidnightZero-*-Linux-x86_64.tar.gz` | Linux x86_64: **VST3** plugin and **Standalone** app |
| `MidnightZero-*-User-Manual.pdf` | The user manual |

## Install
- **Windows:** copy the `Midnight Zero.vst3` folder to `C:\Program Files\Common Files\VST3\` and rescan, or run `Midnight Zero.exe`. If Windows shows "Windows protected your PC", choose **More info**, then **Run anyway**; the app isn't code-signed.
- **Linux:** copy `Midnight Zero.vst3` to `~/.vst3/` and rescan, or run `"./Midnight Zero"`.
