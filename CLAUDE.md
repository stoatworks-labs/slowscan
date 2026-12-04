# slowscan

Slow-scan television over HF, as an FFGL **effect** for Resolume Arena/Avenue.
C++/GLSL, CMake MODULE → universal `.bundle` (macOS) + Windows `.dll`. MIT.

Read `AGENTS.md` before changing the signal chain in `source/sstv/`, the receiver's
timing, or any check's tolerance.

## Commands (CMake)
- Configure: `cmake -B build -DCMAKE_BUILD_TYPE=Release`
- Fast dev build: add `-DCMAKE_OSX_ARCHITECTURES=arm64` (the session build is `build-dev`)
- Universal (what ships): `cmake -B build-universal -DCMAKE_BUILD_TYPE=Release`
- Build: `cmake --build build --parallel`
- Install into Arena: `cmake --install build`. **Do not run this from a session.** It
  writes into `~/Documents/Resolume Arena/Extra Effects`.
- Render a frame offline: `./build/sstest --out /tmp/f.png --size 1920x1080 --frames 200`
- Set anything by name: `--set "Mode=2" --set "SNR=0.3" --set "Clock Error=0.7"`
  (0..1 for sliders, the element index for options)
- Press an event: `--press "Restart@30"`. Feed a synthetic spectrum: `--audio 1`.
  Scroll the card so Live differs from Latch: `--motion`
- List parameters, kinds, defaults and ranges: `./build/sstest --list`
- Footage through the real plugin — **`--pipe`**, raw RGBA frames in, raw RGBA frames
  out, with `--size WxH`, `--fps N` and an optional `--script` of timed cues:
  `ffmpeg … -f rawvideo -pix_fmt rgba - | ./build/sstest --pipe --size 1920x1080 --fps 30 [--script cues.txt] | ffmpeg …`
  A cue line is `frame  Parameter Name  value` (`#` starts a comment), in the same
  units as `--set`; `@audio` is the synthetic spectrum's level. Values interpolate
  linearly between a name's cues and hold before the first and after the last, so a
  step needs two cues a frame apart. Frame *n* is clocked at `n / --fps` (default 60).
  An unknown name exits 2 before any frame; a partial frame at EOF ends the stream
  with exit 0; a closed stdout exits 1.

## Verify
- Everything: `tools/verify.sh` (the shaders through glslc, a fresh universal build,
  every check at 320x180 AND 1280x720, the pipe, the repeat step, the sweep, the bench,
  the bundle, the Arena presets; ~35 s in v0.1.0). v0.1.1's run: "all checks passed" in
  15 steps, 47 `ok`; oxbow skipped (none built beside the worktree)
- The shaders alone: `tools/check-shaders.sh` (needs `brew install shaderc`)
- Line, segment and pixel boundaries to the sample: `./build/sstest --timing`
- The lean is `e T_line / T_pixel`: `./build/sstest --slant`
- Flat fields exact, the ramp, the edge's tau: `./build/sstest --levels`
- Noise against SNR, the closed form and the knee: `./build/sstest --threshold`
- `floor( t s / T_line )` lines; Speed inert per sample: `./build/sstest --progressive`
- The header decodes: `./build/sstest --vis`
- Line Sync holds the edge: `./build/sstest --sync`
- The six-day clock, and the switch onto a millisecond clock with no jump (paced in real
  time, the vote deciding): `./build/sstest --clock`
- Names fit 16 characters: `./build/sstest --names`
- The constructor takes microseconds and touches no disk; the first log line makes the
  folder, through a path with a quote and a space: `./build/sstest --construct` (no GL, in
  `--offline`; always run first, because only a process's first constructor shows the cost)
- The frame is the decoder's picture: `./build/sstest --render --size 320x180`
- The lean, fitted in the rendered frame: `./build/sstest --raster --size 320x180`
- The host's habits (Arena 7.29), GL: `--repeats` (three draws an instant, a thumbnail
  between, run the signal of one and agree byte for byte; a stopped clock still scans past
  8) and `--glstate` (a dirtied host, an unpack buffer bound too: every item handed back,
  the picture unchanged). verify.sh runs both at both rasters
- `--repeat N` (any mode) draws every instant N times at one SetTime. verify.sh's repeat
  step: 200 frames through `--out` and 30 through `--pipe`, once and `--repeat 3`, `cmp`ed
- The checks can fail: `./build/sstest --negative` (sixteen wrong models; from v0.1.1 one
  each for `--repeats` and `--glstate`, none for `--construct`)
- Everything with no GL (what CI runs): `./build/sstest --offline`
- `--pipe` keeps the fleet frame format: `tools/verify.sh` feeds it 2.5 frames and wants
  exactly 2 back, a cue naming no control and wants exit 2, and a closed stdout and wants exit 1
- No dead controls: `python3 tools/sweep.py --binary build/sstest` (`--size WxH`, `--jobs N`)
- Render cost: `./build/sstest --bench`. The CPU chain alone: `./build/sstest --engine`
- What a host sees: `~/Projects/resolume/oxbow/build/oxbow probe build-universal/Slowscan.bundle`
- The Arena presets are current: verify.sh's "Arena presets" step runs the kit's
  `arena_presets.py build . --check` (kit path overridable with `ARENA_PRESETS_KIT`;
  skipped loudly without the backend checkout)

## Arena presets
- Six in Resolume's own menu (`presets/arena/Video Effects/SW Slowscan/`): Clean Path,
  Below the FM Threshold, Deep Fast Fading, Ghost Echo, Carrier on Frequency, Bad Sound
  Card. Ledger `SS01` (`arena_presets_embed(slowscan_core … SS01)`). No Preset control, so
  all six are Arena-only.
- `presets/arena.json` is written by hand. Edit it, then
  `python3 ~/Projects/infrastructure/stoatworks-backend/resolume-presets/arena_presets.py build <worktree>`
  for `presets/arena/**.xml`, which `cmake/ArenaPresets.cmake` compiles in. Commit both: the
  build only embeds the XML.
- A preset writes every control not in `keep`: the ones it names, the defaults for the rest.
  `keep`: Mode, Speed, Transmit, Audio, Audio QRM, Bin Spacing, Cursor, Aspect, Mix, Opacity.
  Restart and the About block are never carried.
- `presets/arena-schema.json` is `arena_presets.py harvest <worktree>` against a running
  Arena; redo it when a control changes. `check` and `shots` need Arena restarted on the new
  build (it reads the preset folder once, at startup).
- `source/ArenaPresets.{h,cpp}` and `cmake/ArenaPresets.cmake` are vendored by the kit's
  `sync.sh`; edit the master. The constructor calls `installBundled`, which writes only inside
  Arena/Avenue, once per process; `STOATWORKS_ARENA_PRESETS=off` stops it.

## Notes
- **The chain is CPU code, the GPU is two passes.** `source/sstv/` is the whole radio:
  `Transmitter` → `Channel` → `Receiver`, stepped per sample by `Engine`. The GPU only
  reads the clip down to 320xN (`Readback`) and composes the received picture
  (`Compose`). A wrong picture is almost always a `source/sstv/` fix.
- **Time is integer.** Segment boundaries are compared in microseconds × fs, as
  64-bit integers; nothing about line timing is accumulated in floating point. The
  only float state is the oscillator phase, reduced to [0, 1) every sample.
- **Speed is how many samples a frame is worth, and nothing else.** No per-sample
  process may read it. `--progressive` proves 1x and 120x bit-identical.
- **Nothing absolute crosses from the host clock.** Frame durations are differences
  of doubles, clamped to 1/240..1/24 s, with the fractional sample carried.
  Resolume's clock has been seen at 499,217 s.
- **Repeat draws:** Resolume draws every instant 2+ times (output, preview, thumbnails)
  at one SetTime. A draw whose host time moved less than `kRepeatSeconds` (0.0005)
  re-composes the picture already uploaded and runs nothing else; the controls, audio,
  Restart, readback, signal and upload are all in `advance()`, which a repeat skips. Put
  new per-frame work there. More than `kMaxRepeats` (8) in a row is a stopped clock. The
  demo has the guard but not the cap, so a paused page holds exactly.
- **The clock switch restates the last reading on the host's clock** when the unit vote
  settles; a step from the wall clock to the host's clamped to 1/24 s, a jump.
- **`HostGLState` (`GLState.h`)** wraps InitGL, ProcessOpenGL and DeInitGL: the host's state
  saved on entry and put back on exit; blend, depth, scissor, cull off and pixel buffers
  unbound for the plugin's passes. `--glstate` dirties all of it first.
- **The constructor must not shell out or touch the disk.** `diag::init()` is in InitGL and
  the log folder is made by mkdir(2) on the first write. `installBundled` is the only disk
  work in the constructor, and only inside Arena/Avenue.
- **Test hooks are always off in the plugin**: `Debug*` on `Transmitter`, `Channel`,
  `Receiver`, `Engine` and `Slowscan`. They exist so `--negative` can break the
  model, not the check.
- **Audio is noise shaped by the bins**, through a 64-tap FIR redesigned when the bins
  change. `Bin Spacing` is the unmeasured bin layout; the bins are read as magnitudes.
- **Parameter names must be unique**: `--set` and the sweep find them by name.
- `SetParamInfo` clamps a STANDARD default into 0..1, so every slider is 0..1 and
  `Controls.h` holds the units. Options are mapped by index.
- Override `SetTextParameter` to return FF_SUCCESS for the About block, or no host can
  instantiate the plugin at all.
- `slowscan_core` is an OBJECT library, not STATIC: the plugin registers itself from a
  file-scope constructor nothing references by name.
- `FFGLScopedFBOBinding.h` is not in the umbrella header; include `<ffglex/FFGLScopedFBOBinding.h>`.
- macOS build must be universal. Verify with `lipo`, never the build log.
- FFGL id is `SS01`, display name `SW Slowscan`.

## Not done yet
- **v0.1.1 in Resolume on macOS: only the presets** (Arena 7.29, all six listed and
  recalled exactly through REST, `arena_presets.py check`; drawn as stills, not checked
  moving). Everything else numeric is measured offline on macOS, plus an `oxbow` load. The
  Windows CI build of v0.1.0 passed the Arena gate 9 of 9 on win-lab (Arena 7.27.1,
  llvmpipe) on 2026-09-24; Audio, Audio QRM and Bin Spacing went untested there, because
  win-lab has no sound device. v0.1.1 on Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded it with every control as declared and listed and recalled all 6 presets exactly; the gate passed 9 checks and failed none (2 skipped).
- **The browser demo's signal chain is a port and nothing checks it.**
  `demo/sstv.js` re-implements `source/sstv/`, and `demo/plugin.js` re-implements
  `Controls.h` and `resolve()`. `check_shaders.py` covers the GLSL only. Change any of
  those and change the page by hand to match.
- No OpenFX port, no Preset control (the Arena presets are Resolume's menu only). The user guide is
  `docs/USER-GUIDE.md`; every claim in it is read from the code, so change both together.
- `StoatworksAbout.h` and `ATTRIBUTIONS.md` are generated by stoatworks-backend's
  `sync-about.py` and `sync-attributions.py`; edit the master lists there, not here.

## Browser demo

`demo/` is the page at **slowscan-demo.stoatworks-labs.com**, deployed from
`wrangler.toml` in this repo: a push to main ships it (`.github/workflows/deploy.yml`,
which checks the live `<head>` is the build), or by hand `cf-run npx wrangler deploy`
from the repo root — no build step; what is committed is what is served. `demo/vendor/` is the shared kit,
copied in from `~/Projects/infrastructure/stoatworks-backend/resolume-demo/` (re-sync
with its `sync.sh slowscan`) and is not a place to edit.

- Serve it: `python3 -m http.server 8947` from `demo/`
- Its shaders are still the plugin's: `python3 demo/tools/check_shaders.py` (in `verify.sh`)
- Verify a deploy **by content, never by status code**:
  `curl -s 'https://slowscan-demo.stoatworks-labs.com/?cb=1' | grep -o '<title>[^<]*'`

## Diagnostics

`source/Diag.{h,cpp}`: a log file only, no crash handler (this runs inside Resolume).
The folder and file are made on the first line logged, never by a shell. Inside Arena that
can be the preset installer's summary line, from the constructor.

    ~/Library/Logs/slowscan/slowscan.YYYY-MM-DD.log        (macOS)
    %LOCALAPPDATA%\slowscan\logs\slowscan.YYYY-MM-DD.log   (Windows)
