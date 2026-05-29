# AGENTS.md

Guidance for AI agents working on **MiniLoopDeck**. See [README.md](README.md)
for the product description; this file covers how to build, the conventions,
and the non-obvious constraints that will bite you.

## What this is

A PlatformIO project with **two firmwares in one repo**:

- **Core2** (`esp32`, board `m5stack-core2`) — the loop deck.
- **StickS3** (`esp32-s3`, board `esp32-s3-devkitc-1`) — a wireless mic.

They talk over **ESP-NOW** using the shared, header-only protocol in
[include/AudioLink.h](include/AudioLink.h).

## Build & flash

```bash
pio run -e m5stack-core2                              # build Core2 (default env)
pio run -e sticks3                                    # build StickS3
pio run -e <env> -t upload --upload-port <COMx>       # flash a specific device
```

- **Always build BOTH envs after a change** — shared headers (`Config.h`,
  `AudioLink.h`) and `include/` are visible to both. A change that compiles for
  the Core2 can still break the StickS3 and vice versa.
- `default_envs = m5stack-core2`, so a bare `pio run` builds the Core2 only.
- Serial ports are user/host specific (e.g. COM11 = Core2 CH9102, COM13 =
  StickS3 native USB). **Do not hardcode ports**; list with `pio device list`
  and confirm before flashing.
- Builds are slow (~1–2 min from clean). Prefer building a single `-e` env.

## Source layout & the split rule

- Core2 code: `src/*.cpp` + `include/*.h`.
- StickS3 code: `src/stick/main_stick.cpp`.
- Shared code: **header-only in `include/`** (so both envs see it without a
  shared `.cpp`).
- The split is enforced in [platformio.ini](platformio.ini) via
  `build_src_filter`: Core2 = `+<*> -<stick/>`, StickS3 = `-<*> +<stick/>`.
  If you add a Core2-only `.cpp` it lands in `src/` and is auto-excluded from
  the stick build. Put stick-only `.cpp` under `src/stick/`.

## Hard constraints (read before changing audio/networking)

- **ESP-NOW callback signature is the OLD one.** This Arduino core (2.0.17 /
  IDF 4.4) uses `void cb(const uint8_t* mac, const uint8_t* data, int len)`.
  Do **not** use `esp_now_recv_info_t` — it won't compile here.
- **Core2 mic ⊕ speaker, never both.** The PDM mic and NS4168 amp share I2S
  pins. `M5.Mic` and `M5.Speaker` must not be active simultaneously. Internal
  recording is two-phase (stop playback, `M5.Speaker.end()` → `M5.Mic.begin()`).
  The remote (StickS3) path deliberately never touches `M5.Mic`, which is what
  makes overdub possible.
- **Audio buffers are in PSRAM** via `heap_caps_malloc(..., MALLOC_CAP_SPIRAM)`.
  Keep large buffers off the internal heap. `BOARD_HAS_PSRAM` is set for both
  envs; the StickS3 needs `board_build.arduino.memory_type = qio_opi` (octal).
- **No dedicated StickS3 board** in PlatformIO yet — it builds on
  `esp32-s3-devkitc-1`. M5Unified detects the real device at runtime, so don't
  assume pin macros; use the M5Unified abstractions (`M5.Mic`, `M5.Display`,
  `M5.BtnA`, `M5.Power`).
- **`SAMPLE_RATE` must match `SAMPLE_RATE_HZ`** (Config.h vs AudioLink.h). Both
  are 16000; keep them in sync if you change the rate.

## Conventions

- C++ / Arduino framework. Match the surrounding style: small classes with a
  single global instance (`Engine`, `Net`, `UI`), `_camelCase` private members,
  tuning constants in `Config.h` (Core2) or `AudioLink.h` (shared protocol).
- The mixer/effects are sample loops in `AudioEngine`. There is **one** place
  that applies a track's effect — `AudioEngine::effectedSample(...)`. Reuse it;
  don't duplicate the FX switch.
- Loop post-processing (onset trim, master quantise, auto-align, fade) lives in
  `AudioEngine::finalizeTake()` and is shared by the internal and remote stop
  paths. Add new take processing there so both paths benefit.
- UI draws directly to `M5.Display`; redraw only on `markDirty()` plus the small
  per-frame refreshers (progress bar, metronome, battery, RF link). The StickS3
  UI renders to an off-screen `M5Canvas` and pushes once (avoid per-frame
  `fillScreen` on the panel — it flickers).
- Keep the Core2 record state machine (`STATE_IDLE/RECORDING/PLAYING` +
  `MicSource INTERNAL/REMOTE`) consistent; remote overdub keeps playback running.

## Verifying changes

- Compile both envs. RAM/Flash summaries print at the end; the Core2 Flash
  jumped to ~15 % once Wi-Fi/ESP-NOW was linked — that's expected.
- Hardware behaviour is user-observed (screen, audio). When you can't test on
  device, say so and describe what to check (RF indicator turns green, OVERDUB
  label appears, no click at loop seam, etc.).
- A `pio device monitor` on the Core2 with DTR/RTS asserted drops it into
  download mode; `monitor_rts/dtr = 0` is set to avoid this.
