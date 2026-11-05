# Thunder Studio

A native UI for **Airwindows Thunder**, following the cream, charcoal and brass
style of [Wider Studio](https://github.com/johandoornenbal/wide),
[ToTape Studio](https://github.com/johandoornenbal/tape) and
[ButterComp Studio](https://github.com/johandoornenbal/codex-tryout).
Independent stereo VST3 edition, with an Apple Silicon build workflow.

![Native editor](docs/ui-preview.png)

| Control | Range | Default |
| --- | --- | --- |
| Thunder | 0–100%, original bass enhancement and dynamics amount | 0% |
| Output | 0–100%, original linear output gain | 100% |

Drag a knob, type a percentage, or double-click to reset. Reset to Default resets
the two knobs and Match/A/B switches with host automation gestures.
Reset Match clears only the learned gain. Parameters support automation and
session recall. Stereo float and double processing are supported.

The illuminated needle measures stereo output RMS in dBFS over a 300 ms
exponential window, with display smoothing. Its scale runs from −30 to +6 dBFS;
values beyond the scale stay at its ends. It returns to the lower stop during
silence, bypass or stopped audio callbacks. It observes output without changing it.

## Original DSP

All three upstream Thunder source files are preserved verbatim under
`third_party/airwindows`. A small host adapter compiles `ThunderProc.cpp` directly.
The original initialization, random dither seeding, parameter defaults, bass
processing, compression and output gain are retained. The optional learned gain and short A/B fades run after the engine;
the Airwindows DSP is unchanged. Parameters are
sampled once per audio block. Tests alone use fixed matching random seeds.

This plugin has its own identity; it does not replace existing Airwindows
instances or load their VST2 state chunks. Thunder can produce output above
0 dBFS; the meter is not a limiter.

## Build on Apple Silicon

Install Xcode Command Line Tools and CMake 3.22+, then:

```sh
cmake -S . -B build-mac -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0
cmake --build build-mac --config Release --parallel 3
ctest --test-dir build-mac -C Release --output-on-failure
```

CMake downloads pinned JUCE 8.0.12. Use `-DJUCE_PATH=/absolute/path/to/JUCE`
for an existing checkout. Output:
`build-mac/ThunderStudio_artefacts/Release/VST3/Thunder Studio.vst3`.

```sh
codesign --force --deep --sign - "build-mac/ThunderStudio_artefacts/Release/VST3/Thunder Studio.vst3"
mkdir -p "$HOME/Library/Audio/Plug-Ins/VST3"
ditto "build-mac/ThunderStudio_artefacts/Release/VST3/Thunder Studio.vst3" \
  "$HOME/Library/Audio/Plug-Ins/VST3/Thunder Studio.vst3"
```

Rescan plugins in your VST3 host. Logic requires AU and cannot load this VST3
build. The GitHub workflow builds, tests, ad-hoc signs and archives the arm64 VST3.
macOS compilation and DAW playback require separate verification on macOS.
Distribution requires appropriate signing and notarization.

## Linux cloud development

```sh
bash scripts/setup-cloud.sh
source scripts/cloud-env.sh
```

The setup script installs tools and a rootless Debian development sysroot outside
the repository, verifies signed package metadata, obtains pinned JUCE, builds the
VST3 and runs CTest. The preview is rendered by the actual native editor test.

DSP-only checks, without JUCE or GUI dependencies:

```sh
cmake -S . -B build-dsp -DTHUNDER_DSP_ONLY=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-dsp --parallel 2
ctest --test-dir build-dsp --output-on-failure
```

The reference suite checks 72 bit-exact float/double cases against the original
VST2 class across 44.1/48/96/192 kHz, both parameter extremes and midpoints,
silence and variable block sizes. Wrapper checks cover parameter bindings, reset,
state recall, float/double processing and rendering the editor.

## Licenses

Airwindows Thunder © Chris Johnson, MIT. Wrapper/UI: MIT, following the reference
projects. JUCE is separately AGPLv3/commercial licensed. See [THIRD_PARTY.md](THIRD_PARTY.md).
This is an independent edition, not an official Airwindows release.

## Verified in this workspace

The Linux VST3 builds and all five CTest suites pass: neutral/output behavior,
72 bit-exact upstream comparisons, and native editor/control/state checks.
The complete wrapper also matches the engine bit-exactly in float and double
processing, including while output metering runs. The screenshot above is rendered
from the actual editor. macOS binaries and DAW playback have not been tested here.

## Level matching and interface size

Play a representative section, then click **Learn Match**. Stereo BS.1770 gated
LUFS measurements compare the original input with Thunder output before any
compensation. Learning pauses on silence and finishes after 15 seconds of accepted
audio. **Finish Learning** accepts at least 3 seconds. The signed adjustment and
input/processed LUFS appear in the display. The gain stays fixed until you relearn
or use **Reset Match**; relearn after changing Thunder or Output.

**Match ON/OFF** preserves the learned gain. **A: Original / B: Processed** compares
the original input with the processed path using short fades. Gain is capped at
±24 dB and does not limit peaks or guarantee headroom. Matching uses bounded
storage without audio-thread allocations and never feeds back into Airwindows DSP.
Learned gain and Match/A/B switches are saved with sessions; older sessions load
without a learned adjustment. The RMS meter observes the final output.

The top-right menu offers **Small (75%)**, **Medium (100%)**, and **Large (125%)**.
The whole interface scales proportionally. The selection is saved per instance
with the session and retained when reopening the editor. Older sessions open at
Medium. The implementation follows the level matching and scaling used in Wide.
