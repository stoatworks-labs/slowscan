# slowscan

> **AI-assisted project.** This codebase was created with [Claude](https://claude.com/claude-code)
> (Anthropic), directed and reviewed by a human author. On macOS, Resolume has only checked
> v0.1.1's presets: in Arena 7.29 all six are listed and each recalls exactly through Arena's
> REST API, and each was drawn there as a still, never watched moving. Apart from that, the one
> host it's run in on a Mac is [oxbow](https://github.com/stoatworks-labs/oxbow), which is a
> real FFGL host but isn't Resolume. On Windows, a build of v0.1.0 loads, registers and renders
> in Resolume Arena 7.27.1 with every control as declared, on software rendering. v0.1.1 on
> Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded it with every control as declared and listed and recalled all 6 presets exactly; the gate passed 9 checks and failed none (2 skipped). Everything else is measured by an offline harness that drives the
> real plugin class and the signal chain it owns and checks each claim against its closed form,
> with sixteen negative controls to show the checks can fail. The full rundown is under
> [Status](#status).

Slow-scan television over HF, as an FFGL effect for [Resolume](https://resolume.com)
Arena and Avenue. Your clip goes out as audio tones, crosses a noisy, fading HF path, and
gets painted back a line at a time by a receiver whose clock is a touch off.

The [project page](https://stoatworks-labs.com/software/slowscan/) has the downloads, the [user guide](https://stoatworks-labs.com/software/slowscan/guide/) and the video.

![A test card received over a fading HF path: the new picture overwriting the old from the top with a green cursor on the arriving line, a slant from a receiver clock 60 ppm off, noise streaks, and a colour fringe down the left edge where the slant has pulled the end of one scan into the start of the next](docs/hero.png)

<sub>One frame, rendered by `sstest`, the offline harness, rather than captured from
Resolume. Martin M1 at 40x through a 15 dB channel with deep fading and a receiver
clock 60 ppm fast. The card scrolls, so the picture arriving (above the cursor) isn't
the picture it's overwriting (below it).</sub>

**[Try it in your browser](https://slowscan-demo.stoatworks-labs.com)**: the
plugin's own readback and compose shaders in WebGL2, wrapped round a JavaScript port of
its whole signal chain (the station, the HF channel and the decoder). It's a port
rather than the plugin, and it has no audio input, so have a read of what
[the page itself says it doesn't reproduce](https://slowscan-demo.stoatworks-labs.com).

<!-- downloads:start -->

## Download

**[v0.1.1](https://github.com/stoatworks-labs/slowscan/releases/tag/v0.1.1)** — prebuilt for macOS and Windows. Pick your platform:

<details>
<summary><b>macOS</b> — Universal (Apple Silicon + Intel)</summary>

| Build | Download | Size |
| --- | --- | --- |
| Universal (Apple Silicon + Intel) · .dmg disk image | [`slowscan-0.1.1-macos-universal.dmg`](https://github.com/stoatworks-labs/slowscan/releases/download/v0.1.1/slowscan-0.1.1-macos-universal.dmg) | 283 KB |
| Universal (Apple Silicon + Intel) · .zip archive | [`slowscan-macos-universal.zip`](https://github.com/stoatworks-labs/slowscan/releases/latest/download/slowscan-macos-universal.zip) | 237 KB |

</details>

<details>
<summary><b>Windows</b> — x64</summary>

| Build | Download | Size |
| --- | --- | --- |
| x64 · .exe installer | [`slowscan-0.1.1-windows-x86_64-setup.exe`](https://github.com/stoatworks-labs/slowscan/releases/download/v0.1.1/slowscan-0.1.1-windows-x86_64-setup.exe) | 276 KB |
| x64 · .zip archive | [`slowscan-windows-x86_64.zip`](https://github.com/stoatworks-labs/slowscan/releases/latest/download/slowscan-windows-x86_64.zip) | 150 KB |

</details>

All builds, checksums and release notes: [github.com/stoatworks-labs/slowscan/releases](https://github.com/stoatworks-labs/slowscan/releases).

macOS builds are signed and notarised and open normally. The Windows builds are unsigned, so SmartScreen warns once.

<!-- downloads:end -->

## The one idea

Slow-scan television sends a still picture down a voice radio channel as audio. Each
pixel is a tone, 1500 Hz for black to 2300 Hz for white, sent a line at a time, with
a 1200 Hz pulse between lines. A Martin M1 picture takes almost two minutes, which is long
enough to put the kettle on. At the other end an FM discriminator turns the tones back into brightness, and the decoder
paints each line as it arrives.

The plugin builds the actual chain, **source → tones → HF channel → discriminator →
line timing → picture**, and runs it on the CPU at 11,025 samples a second. The
clip is read back at the mode's resolution and sent. What reaches the screen is
whatever the receiver made of it.

## What falls out

None of this is drawn. It's all the chain doing what it does:

- **Slant.** The receiver times lines from its own sound-card clock. If that clock
  is a few ppm off, each line starts a fraction of a pixel early or late, and a
  vertical edge leans by `e × T_line / T_pixel` pixels a line: 0.29 at 300 ppm in
  Martin M1. `Slant Correct` subtracts a set ppm, as the decoders' slant adjustment
  does. `Line Sync` re-anchors every line on its 1200 Hz pulse and the lean goes away.
- **Colour fringes on the slanted edge.** Martin sends green, blue and red one after
  another. When the slant pulls a line early, the start of each colour scan picks
  up the end of the one before it.
- **Progressive arrival.** The new picture overwrites the old one from the top, a
  line at a time, and the line arriving is marked by the cursor.
- **Noise streaks.** Below the FM threshold, around 3 dB SNR in 3 kHz here, the
  discriminator starts throwing clicks (whole-cycle phase slips) and the picture
  turns to streaks.
- **Horizontal smear.** `Rx Bandwidth` is the discriminator's lowpass. Narrow it and
  edges smear to the right over its time constant.
- **Fading.** A seeded Clarke model with a Doppler spread of `Fade Rate`. FM doesn't
  dim in a fade: a fade takes the SNR with it, so it shows up as a band of noisy
  lines.
- **Ghosts and combing.** A second path at `Multipath` ms interferes with the first.
- **Vertical stripes.** A carrier on frequency (`QRM Freq`, `QRM Level`) beats with
  the picture tones and drags the discriminator with it.
- **Audio is interference.** Resolume hands an effect 64 FFT bins, not a waveform.
  So the audio routed into the plugin goes on air as noise shaped by those bins,
  and the music lands in the picture wherever its spectrum overlaps the SSTV band.

`Speed` runs the two-minute picture in as little as a second. All it changes is how
many samples a video frame is worth. Every process is defined per sample, and the
harness proves that 24 lines of a noisy, fading picture come out bit-identical at 1x
and at 120x.

### The honest limit

Audio interference is noise shaped by the host's spectrum, because a spectrum is all
the host gives you. Nobody has measured how Resolume lays out its 64 bins, so
`Bin Spacing` exposes the assumption (Linear to 22.05 kHz, or Log from 20 Hz to 20
kHz), and the bins are read as magnitudes. The fading is flat. The HF channel is one
path, or two, rather than the multi-tap ionospheric model a propagation lab would use.
The receiver is one decoder design (analytic bandpass, phase-difference
discriminator, one-pole lowpass), not MMSSTV's or QSSTV's. When a header fails to
decode, the receiver starts the picture from the station's own clock two lines in,
the way an operator would press Start. It doesn't search for the picture's start by
correlation.

[![Slowscan: slow-scan television over HF, for Resolume](docs/video-thumb.png)](https://www.youtube.com/watch?v=LmPvFRQsDWI)

*[Watch it](https://www.youtube.com/watch?v=LmPvFRQsDWI) (63 seconds): pictures arriving line
by line under the cursor, SNR falling through the FM threshold into streaks, a fade taking the
SNR with it, a multipath echo on every edge, a 250 ppm clock leaning the picture and Slant
Correct taking it off, a QRM carrier tuned across the picture's tones, the audio going on air,
and a switch to Robot 36. It's all the plugin's own output. An FFGL plugin doesn't have a window
to film, so the footage comes from this repo's offline harness (`sstest --pipe`, driven by a cue
sheet) rather than off a screen, and the clips are Resolume's bundled demo media.*

## Controls

| Group | |
| --- | --- |
| **Mode** | Mode (Martin M1, Scottie S1, Robot 36, or Auto VIS, which cycles the three and decodes each from its header), Speed (1x–120x, log), Transmit (Latch: the frame grabbed when a picture starts, as a station sends a stored image; Live: each line from the clip as it is sent). |
| **Channel** | SNR (−10 to 40 dB in 3 kHz), Fade Depth (0 is a wire, 1 is pure Rayleigh), Fade Rate (0.02–5 Hz Doppler spread), Multipath (0–8 ms), Multipath Level, QRM Freq (300 Hz–3 kHz), QRM Level, Audio QRM (the audio input as interference), Bin Spacing (Linear or Log: the unmeasured bin layout). |
| **Receiver** | Rx Bandwidth (100 Hz–3 kHz discriminator lowpass), Sync (Free-run or Line Sync), Clock Error (±300 ppm), Slant Correct (±300 ppm, subtracted). |
| **Display** | Cursor, Aspect (Fit, a 4:3 box with a transparent surround; Fill, stretched), Mix, Restart (a new picture now). |

The defaults give you a picture every three seconds (Martin M1 at 40x) over a clean-ish
25 dB path with some slow fading, and a receiver clock 30 ppm fast, so the picture
leans a little.

## Presets in Resolume's preset menu

From v0.1.1, Resolume's own preset menu (the dropdown at the top of the effect's panel)
has six presets for SW Slowscan. The plugin has no Preset control, so all six are
Arena-only. Each sets the whole Channel and Receiver groups: the values named here, and
the defaults for the rest.

- **Clean Path**: 40 dB, no fading and a receiver clock that's exactly right. The picture
  comes through clean and stands up straight.
- **Below the FM Threshold**: SNR down to 3 dB, at the FM threshold, so the discriminator
  throws clicks and the picture breaks up into speckle and streaks.
- **Deep Fast Fading**: pure Rayleigh fading (Fade Depth 1) at a 1.26 Hz Doppler spread, on
  the default 25 dB path. Bands of noisy lines come and go, busier as Speed goes up.
- **Ghost Echo**: a second path 6 ms late at 0.6 of the first's strength, so every edge has
  an echo about 13 pixels to its right in Martin M1.
- **Carrier on Frequency**: a carrier at 1893 Hz, in the middle of the picture's tones, at
  0.4 of the picture's strength. The picture fills with fine stripes.
- **Bad Sound Card**: the receiver's clock 300 ppm fast, the end of the range. The picture
  leans 0.29 pixels a line in Martin M1, 75 over the picture, with colour fringes down the
  slanted edge. Set Slant Correct to the end too, or switch Sync to Line Sync, and it stands
  up again.

There's nothing to install: the first time Arena or Avenue loads the plugin, it writes them
into `Documents/Resolume Arena/Presets/Video Effects/SW Slowscan/` (Avenue's own folders in
Avenue) before Resolume reads that folder. Loaded anywhere but Resolume, it writes nothing.
They leave the Mode group (Mode, Speed, Transmit), the audio controls (Audio, Audio QRM, Bin
Spacing), Cursor, Aspect, Mix and Arena's own Opacity alone: what's sent and how fast, what
you've routed in, and how it sits on your layer. Slowscan only replaces a preset it wrote and
you haven't changed: edit one and yours stays, delete one and it stays gone. Delete the
`SW Slowscan` folder to get them all back, or set `STOATWORKS_ARENA_PRESETS=off` to stop it
writing anything.

## Status

**v0.1.1, and still early days.** v0.1.0 came out on 23 September 2026. v0.1.1 adds the
presets above, and:

- The signal runs at the Speed you set. Resolume draws each frame more than once, for its
  output, its preview and its thumbnails, and every draw ran at least 1/240 s of signal, so
  with three draws a frame the pictures arrived half as fast again as Speed said, and the
  preview showed a different picture from the output. Now only the first draw of an instant
  runs the radio; the others show the picture already received.
- No jump a moment after loading. On the frame where the plugin switched onto Resolume's
  clock it took a full 1/24 s step, a few lines at once. That frame now takes Resolume's own
  step.
- Slowscan hands Resolume's graphics state back exactly as it found it, and nothing Resolume
  leaves set can reach the picture. Before, a host with a pixel buffer bound made every draw
  fail, and the plugin left the host's program, vertex array, texture units and pixel
  alignment changed.
- It loads faster: creating one no longer runs a shell command (4.9 ms) or touches the disk,
  and the log works whatever your home folder's name contains.

### Measured offline, on macOS

`tools/verify.sh` passes on this Mac (M4 Max, macOS 26.4.1) against a fresh
universal Release build, running every check at **two rasters**, 320×180 and
1280×720. What it establishes, in numbers:

| check | result |
| --- | --- |
| `--timing` | all 256 / 256 / 240 line starts, every segment boundary on three lines and all 320 pixel boundaries of a scan equal `ceil( t × fs )` for their constants, in all three modes; drift over a frame is a ceiling (worst 0.9997 samples), never a sum; the phase advances by exactly f/fs every sample |
| `--slant` | at ±100 and ±300 ppm the fitted lean is within **5e-5 px/line** of `e × T_line / T_pixel` in Martin M1 and Scottie S1, against a tolerance of 0.0023 (one sample through the fit); a whole-pixel drift of 40 moves the thresholded edge 40 columns, a fractional 40.5 moves it 40 or 41 |
| `--levels` | flat black, grey and white come back to the exact 8-bit value (180,090 samples); a ramp is within 0.0027 of its closed form (bound 0.0051); an edge's tail decays with τ = **5.797 px** against the one-pole's 5.797 |
| `--threshold` | above the knee the pixel variance is **within 2%** of the linearised discriminator's closed form, computed from the receiver's own filters (tolerance 5.7–7.1%, four standard errors plus 1/CNR); the knee, 1 dB over the linear law, measured at **3.70 dB** SNR against Rice's **3.11 dB** (tolerance 2.78 dB, derived from the model's two approximations) |
| `--progressive` | at 1x, 40x and 120x, every asserted frame had exactly `floor( t s / T_line )` lines replaced (789 frames); 24 lines of a noisy, fading, multipath picture at 1x and 120x are **bit-identical**; a mode change from Martin M1 to Robot 36 and back leaves the old picture's colours within one code until the new picture paints over it |
| `--vis` | VIS 44, 60 and 8 decode back to Martin, Scottie and Robot with no manual start, line 0 placed within 1 sample; a header sent with the wrong parity is a manual start that lands 0 samples from where a decoded one would; Auto VIS decodes three pictures in turn |
| `--sync` | at 300 ppm, where Free-run would drift 75 px, Line Sync holds the edge within **0.24 px** (bound 0.40, derived), one sync pulse per line, no jumps |
| `--clock` | 600 frames at t = 0 and at t = 499,217 s ask for the same running sample total to one sample; the same subtraction in a float gets 599 of 599 frame durations wrong. From v0.1.1, on a millisecond clock from 88,113,550 ms paced in real time, the frame that switches onto it takes the host's own step (9.008 ms against 9.008); v0.1.0 was 34.16 ms off there |
| `--construct` | from v0.1.1: the process's first constructor takes 0.14 ms (bound 1 ms; v0.1.0 took 4.9) and makes no log folder; the first log line makes it, through a path with a quote and a space in it |
| `--render` | every resolvable probe of the frame is the decoder's pixel, byte for byte, cursor included; the letterbox is transparent black; the readback hands the station the clip the right way up; Mix 0 is the clip byte for byte; a resize mid-run keeps every row not being written |
| `--raster` | the lean fitted in the **rendered** frame at ±150 ppm is 0.14637 px/line against 0.14634 at 1280×720 (tolerance 0.018) and 0.14684 at 320×180 (tolerance 0.030) |
| `--repeats` | from v0.1.1: 40 instants each drawn three times (the output, a thumbnail at a quarter of the size, the preview), as Resolume draws them, run exactly the signal of 40 drawn once (1.000x), the last frame is byte-identical, and the output and preview of every instant agree byte for byte; past 8 draws at one time a stopped clock still scans. v0.1.0 ran 1.500x, and 39 of 40 instants differed |
| `--glstate` | from v0.1.1: a host state dirtied in everything the plugin touches comes back unchanged from InitGL (20 items) and from each of 40 draws (19), with no GL errors, and the picture drawn under it is byte-identical to a clean one; with a pixel-unpack buffer bound as well, 40 of 40 draws succeed. v0.1.0 left 10 of 19 changed, and failed every draw with an unpack buffer bound |
| repeat (`verify.sh`) | from v0.1.1: 200 frames drawn three times an instant are the frames drawn once, byte for byte, through `--out` and through `--pipe` |
| `--negative` | sixteen broken models, each failing the bound that should catch it: a 50 ppm line, the clock term dropped (twice, CPU and rendered), the tone's phase reset per pixel, no lowpass, the SNR stated 3 dB wrong, the signal 1% fast, the fade rate multiplied by Speed, the old picture left in the wrong colour model on a mode change, a wrong parity bit, a manual start a group delay early, Line Sync off, a float clock, the picture uploaded a row low, and from v0.1.1 every draw advancing (the same instant again included) and the host's GL state left as the passes left it |
| mutation | one character of the shipped compose shader (`1.0 - inner.y` to `1.0 + inner.y`) was caught by `--render` and `--raster` at both rasters, then reverted |
| `tools/sweep.py` | all **20** swept controls measurably change the picture |
| shaders | all 3 compile through `glslc`, not merely through Apple's driver |
| the bundle | universal (`x86_64 arm64`), exports `plugMain`, ad-hoc signs; `oxbow` reports `SW Slowscan` / `SS01` / `effect` and renders 120 frames through `plugMain` |
| Arena presets | from v0.1.1: the preset XML compiled in is what `presets/arena.json` says (the preset kit's `build . --check`) |

Render cost at the defaults (40x), best of three runs of 60 frames after a warm-up,
`glFinish` both sides, on a GPU and CPU shared with other work: **1.04 ms** at 720p,
**1.02 ms** at 1080p, **1.04 ms** at 4K. The cost is nearly all the CPU signal
chain, which doesn't care about the output size. It scales with Speed: **0.29 ms**
a frame at 1x and **2.58 ms** at 120x (1080p). The chain alone runs 11 million samples
a second at the defaults, 6 million with everything on (multipath, QRM, audio). At
120x that's 2.0 ms and 3.7 ms of CPU a frame, on the host's render thread.
macOS figures only.

### In Resolume, on macOS

**Resolume Arena 7.29**, v0.1.1: Resolume has only checked the presets. The plugin
loaded, and every one of the six presets is listed under SW Slowscan and recalls exactly
the values `presets/arena.json` asks for, read back through Arena's REST API. Each was
drawn there as a still on a test picture; none was watched moving, so the fixes above are
proven by the harness, not in Resolume.

### In Resolume, on Windows

**Resolume Arena 7.27.1** (win-lab, Mesa llvmpipe, no GPU, 2026-09-24): a CI build of
v0.1.0 loads from Extra Effects, registers as `SW Slowscan` / `SS01` / effect, all 27
host controls match the declaration in name, order, type, range and default, it
renders, and Arena's log stays clean: 9 of 9 of the fleet gate's checks. 18 controls
moved the picture, 4 of them under a precondition. The three audio-driven controls,
Audio, Audio QRM and Bin Spacing, couldn't be tested, because win-lab has no sound
device. Software rendering says nothing about a GPU or about speed. v0.1.1 on Windows:
Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded it with every control as declared and listed and recalled all 6 presets exactly; the gate passed 9 checks and failed none (2 skipped).

### Not established

**On macOS, Resolume has only checked the presets**, through its REST API. Everything
in the offline section was compiled, rendered and measured offline against the real
plugin class in a headless CGL context, plus an `oxbow` load. Still untested:

- the v0.1.1 fixes (repeat draws, the clock switch, the GL state, the constructor) in
  Resolume itself: the harness proves them against what Arena does, but nobody has
  watched them there;
- how 21 parameters in four groups, one of them the audio input, present in
  Arena's inspector on a Mac;
- whether Resolume's FFT bins are laid out as either `Bin Spacing` assumes;
- whether 3.7 ms of CPU a frame at 120x is comfortable on a busy show machine;
- what the host's real clock does over a long session.

It hasn't been through a show yet.
There's no OpenFX port; it wasn't in scope for 0.1.0. The browser demo, linked at
the top, runs the plugin's shaders over a hand port of its signal chain, and
nothing checks a port except somebody reading it.

The [user guide](docs/USER-GUIDE.md) covers every control, what it does and why.

## Build

You'll need CMake 3.15+, a C++17 compiler and the FFGL SDK submodule.

```bash
git clone --recursive https://github.com/stoatworks-labs/slowscan
cd slowscan
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
cmake --install build     # into ~/Documents/Resolume Arena/Extra Effects
```

macOS builds are universal (Apple Silicon + Intel) by default. Add
`-DCMAKE_OSX_ARCHITECTURES=arm64` for a faster dev build. Windows needs GLEW via
vcpkg.

## Building and testing

The offline harness renders the real plugin class headlessly, on a synthetic 60 fps
clock:

```bash
./build/sstest --out /tmp/frame.png --size 1920x1080   # the test card, received
./build/sstest --list                                  # every control, kind and default
./build/sstest --timing --slant --levels --threshold   # the chain, no GL
./build/sstest --progressive --vis --sync --clock
./build/sstest --render --raster --size 320x180        # the rendered frame
./build/sstest --repeats --glstate --size 320x180      # Resolume's repeat draws and GL state
./build/sstest --construct                             # the constructor takes microseconds, no disk
./build/sstest --out /tmp/f.png --frames 200 --repeat 3   # any render, drawn three times an instant
./build/sstest --negative                              # and the checks can fail
./build/sstest --bench --engine                        # 720p to 4K, and the CPU chain
python3 tools/sweep.py                                 # no control is silently dead
tools/verify.sh                                        # all of it, on a fresh universal build
```

Every check takes `--size`. Run the rendered ones at 320×180 as well as whatever raster
you care about. `--offline` runs everything that needs no GL, which is what CI does.

The presets in Resolume's menu are written by hand in `presets/arena.json`.
`arena_presets.py build .`, from the fleet's preset kit
(stoatworks-backend/resolume-presets), turns that into the XML under `presets/arena/`,
which is committed and compiled into the plugin, and `tools/verify.sh` checks it's
current.

See [`CLAUDE.md`](CLAUDE.md) for the full command reference and
[`AGENTS.md`](AGENTS.md) for the model and the traps.

<!-- attributions:start -->
This project is built on other people's work — see [ATTRIBUTIONS.md](ATTRIBUTIONS.md).
<!-- attributions:end -->

## Licence

MIT — see [LICENSE](LICENSE).
