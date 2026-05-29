# Contributing

Thanks for your interest! This is a small experimental hobby project, so things
are kept simple.

## Reporting issues

Open a [GitHub issue](https://github.com/marceld23/MiniLoopDeck/issues) and
describe what you did, what you expected, and what happened. For hardware quirks
please mention which device (Core2 / StickS3) and your M5Unified version.

## Pull requests

- Build both PlatformIO environments before opening a PR:
  `pio run -e m5stack-core2` and `pio run -e sticks3`.
- Match the existing code style and keep changes focused.
- See [AGENTS.md](AGENTS.md) for the project layout and the non-obvious
  constraints (mic/speaker sharing, ESP-NOW signature, PSRAM, the two-env split).

No formal process beyond that — keep it friendly and lo-fi. 🎛️
