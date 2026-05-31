# kdenlive-cpp-cli — Hard Goals

## What This Project Is

A C++ command-line tool that provides **every feature Kdenlive has**, without the GUI.

The CLI operates on `.kdenlive` project files — the same format the official Kdenlive application produces. Every file this CLI creates or modifies must be fully compatible with Kdenlive and open correctly in the GUI.

## Core Principles

### 1. MLT Is Our API, Not XML

The [MLT Framework](https://mltframework.org/) is the engine Kdenlive uses internally. All timeline operations (tracks, clips, effects, transitions, compositions, titling, audio mixing, keyframes, etc.) happen through MLT's C++ API (`mlt++`).

- **Load**: Parse `.kdenlive` XML into MLT object tree (`Mlt::Tractor`, `Mlt::Playlist`, `Mlt::Producer`, `Mlt::Service`)
- **Operate**: Manipulate MLT objects using the same API Kdenlive uses internally
- **Save**: Serialize MLT objects back to XML via `Mlt::Consumer`

We never hand-craft XML for timeline operations. XML manipulation via `QDomDocument` is only used for Kdenlive-specific metadata that lives outside MLT (document properties, project settings, guide categories, etc.).

### 2. Never Guess, Never Assume, Never Reverse Engineer

Every piece of behavior must be traced back to one of:
- **Kdenlive source code** (v26.04.1, cloned from `KDE/kdenlive`) — the authoritative reference for how operations work
- **MLT API documentation/source** — the authoritative reference for what MLT supports
- **Verified output** — tested by opening in Kdenlive GUI and confirming correctness

When implementing a feature, the process is:
1. Read the relevant Kdenlive source code
2. Understand the MLT API calls it makes
3. Implement the same calls in our CLI
4. Verify the output opens correctly in Kdenlive

### 3. Testable, Not Manual

Every feature must have automated tests that do NOT require opening the Kdenlive GUI. Testing strategies:
- Generate a project with our CLI, load it with MLT, assert the object tree matches expectations
- Generate a project with our CLI, generate the same project with Kdenlive, diff the structures
- Round-trip tests: create → modify → save → reload → verify state is consistent

Manual GUI verification is used only during initial development and for visual/layout concerns.

## What This Project Is NOT

- **Not a GUI** — we do not recreate Kdenlive's interface, timeline view, monitors, or dialogs
- **Not a video editor** — we do not process video/audio. We manipulate project files
- **Not a fork of Kdenlive** — we are a thin CLI layer that uses MLT (the same engine Kdenlive uses) directly
- **Not a reverse-engineering effort** — we read Kdenlive source code and import patterns, we do not guess at XML formats
- **Not a subset** — the goal is feature parity with Kdenlive, not a limited subset

## Scope

### In Scope (eventually)

Every feature Kdenlive offers through its GUI, including but not limited to:
- Project creation and configuration (profiles, project settings)
- Track management (add, remove, reorder, rename, lock, mute, blind)
- Clip operations (add, remove, move, trim, split, copy, paste, speed change)
- Effects and filters (add, remove, configure, keyframes)
- Compositions/transitions (add, remove, configure, luma files)
- Title clips (create, edit — via titler XML format)
- Subtitles (add, remove, edit, import/export)
- Audio mixing (volume, pan, audio tracks)
- Guides and markers (add, remove, categories)
- Proxy generation and external proxy
- Rendering/export (via MLT's consumer API)
- Project archival
- Sequences (nested timelines)

### Out of Scope

- Real-time playback or monitoring
- GPU-accelerated preview
- Capture from cameras or screens
- Plugin UI (speech-to-text model management, etc.)
- Anything that only exists as a GUI widget with no underlying data operation

## Dependencies

- **MLT Framework** (`mlt++-7`, `mlt-framework-7`) — timeline engine
- **Qt6** (`QtCore`, `QtXml`) — XML parsing for metadata, CLI argument handling
- **Kdenlive v26.04.1 source** — reference implementation, not linked against

## License

GPL-3.0-only, matching Kdenlive's license.
