# Third-party notices

Midnight Zero is Copyright (C) 2026 LexLongcoding and licensed under the GNU Affero General Public
License v3.0 or later (see `LICENSE`). It is built on, and its binaries include, the following:

| Component | Used for | License |
|---|---|---|
| [JUCE](https://juce.com) 8.0.9 (fetched at build time) | Audio plugin and app framework | AGPLv3 (Midnight Zero uses JUCE under the AGPLv3). JUCE's own bundled libraries are listed in its `LICENSE.md` |
| [VST 3 SDK](https://github.com/steinbergmedia/vst3sdk) (bundled with JUCE) | VST3 plugin format | GPLv3 option of the SDK as bundled with JUCE 8.0.9 |
| [music-synthesizer-for-android](https://github.com/google/music-synthesizer-for-android) (msfa), Copyright 2012-2013 Google Inc. | Envelope, level, key-scaling and LFO behavior and the 32 classic algorithms, rewritten for floating point in `Source/dsp/` | Apache License 2.0 (`packaging/licenses/Apache-2.0.txt`) |
| [Michroma](https://github.com/googlefonts/Michroma-font) | Logo lettering | SIL Open Font License 1.1 (`Resources/Fonts/OFL-Michroma.txt`) |
| [Barlow Semi Condensed](https://github.com/jpt/barlow) | Interface font | SIL Open Font License 1.1 (`Resources/Fonts/OFL-Barlow.txt`) |
| [Decu6000](https://github.com/LexLongcoding/Decu6000) and [Dzira](https://github.com/LexLongcoding/Dzira), by LexLongcoding | Step sequencer | AGPL-3.0-or-later |

**Changes to msfa:** the fixed-point code was rewritten as floating-point C++, extended from six
operators to eight, and given extra waveforms, routings, filters and effects.

All presets, kits and drum voices were written for Midnight Zero. No Yamaha voice data is included.

DX7 is a trademark of Yamaha Corporation. VST is a trademark of Steinberg Media Technologies GmbH.
Midnight Zero is not affiliated with or endorsed by either company.
