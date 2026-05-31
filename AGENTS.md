# kdenlive-cpp-cli — Hard Goals

## What This Project Is

A C++ command-line tool that provides **every feature Kdenlive has**, without the GUI.

The CLI is a **thin layer** on top of Kdenlive's own code. It links against `kdenliveLib` (Kdenlive's static library) and calls the same functions the Kdenlive GUI calls. We do not re-implement any Kdenlive logic.

## Core Principles

### 1. Call Kdenlive's Code, Don't Re-implement It

This is the single most important principle. Every operation must be a direct call to an existing Kdenlive class or method:

| Want to... | Call this |
|-----------|----------|
| Create a project | `KdenliveDoc::createEmptyDocument()` |
| Open a project | `KdenliveDoc::Open()` |
| Add a track | `TimelineModel::requestTrackInsertion()` |
| Remove a track | `TimelineModel::requestTrackDeletion()` |
| Add a clip | `TimelineModel::requestClipInsertion()` |
| Add an effect | `TimelineModel::addTrackEffect()` |
| Save | `KdenliveDoc::saveSceneList()` |
| List profiles | `ProfileRepository::getAllProfiles()` |

We **never** write our own version of what Kdenlive already does. If a feature exists in Kdenlive's GUI, the underlying function already exists in `kdenliveLib`. Our CLI calls it.

### 2. Build Inside Kdenlive's Source Tree

Our CLI is a CMake target added to Kdenlive's `src/CMakeLists.txt`:

```cmake
add_executable(kdenlive-cpp-cli /path/to/our/main.cpp)
target_link_libraries(kdenlive-cpp-cli kdenliveLib)
```

This means:
- We inherit all of Kdenlive's dependencies (Qt6, KDE Frameworks 6, MLT, FFmpeg, etc.)
- We get automatic access to all of Kdenlive's classes
- When Kdenlive updates, we rebuild and get the changes
- No duplicate dependency management

### 3. Headless Operation Only

Kdenlive already supports headless operation (proven by its test suite and `--render` mode). Our CLI uses the same initialization:

```cpp
QApplication app(argc, argv);        // Required for signals/slots
Core::build(packageType, true);      // testMode=true, no MainWindow
MltConnection::construct(path);      // MLT initialized
pCore->initHeadless(url);            // Load project without GUI
```

No `MainWindow`, no widgets, no QML, no monitors. Just the core data model.

### 4. Never Guess, Never Assume, Never Reverse Engineer

Every piece of behavior must be traced to:
- **Kdenlive source code** (`kdenlive_src/`) — the authoritative reference
- **MLT API** — the engine Kdenlive uses

The process for any feature:
1. Find the relevant method in Kdenlive's source
2. Call that method from our CLI
3. Verify the output opens correctly in Kdenlive GUI

We never hand-craft XML. We never guess at formats. We call existing code.

### 5. Testable, Not Manual

Every feature must have automated tests. Kdenlive's test suite (Catch2 in `tests/`) demonstrates the pattern:

```cpp
// Create timeline without GUI
std::shared_ptr<TimelineItemModel> tim = KdenliveTests::createTimelineModel(uuid, undoStack);

// Perform operations
int trackId;
tim->requestTrackInsertion(-1, trackId, "Video 1", false);

// Assert state
QVERIFY(tim->getTrackById(trackId)->isVideoTrack());
```

Manual GUI verification is used only during initial development.

## What This Project Is NOT

- **Not a GUI** — no timeline view, monitors, dialogs, or widgets
- **Not a video editor** — we manipulate project files, not video/audio streams
- **Not a re-implementation** — we don't write our own track management, effect handling, etc.
- **Not a standalone project** — we are built on top of Kdenlive's source and depend on it
- **Not a fork** — we don't modify Kdenlive's code, we add a new target to its build

## Scope

### In Scope (eventually)

Every feature Kdenlive offers through its GUI, including:
- Project creation and configuration (profiles, project settings)
- Track management (add, remove, reorder, rename, lock, mute, blind)
- Clip operations (add, remove, move, trim, split, copy, paste, speed change)
- Effects and filters (add, remove, configure, keyframes)
- Compositions/transitions (add, remove, configure)
- Title clips (create, edit)
- Subtitles (add, remove, edit, import/export)
- Audio mixing (volume, pan)
- Guides and markers (add, remove, categories)
- Proxy generation
- Rendering/export
- Project archival
- Sequences (nested timelines)

### Out of Scope

- Real-time playback or monitoring
- GPU-accelerated preview
- Capture from cameras or screens
- Plugin UI (speech-to-text model management, etc.)
- Anything that only exists as a GUI widget with no underlying data operation

## Dependencies

All inherited from `kdenliveLib`. Our CLI does not declare its own dependencies.

| Category | Dependencies |
|----------|-------------|
| **Qt6** | Core, Widgets, Svg, Quick, QuickControls2, Concurrent, QuickWidgets, Multimedia, MultimediaWidgets, NetworkAuth, SvgWidgets, Xml, Test |
| **KDE Frameworks 6** | I18n, Archive, Bookmarks, Codecs, CoreAddons, Config, ConfigWidgets, KIO, WidgetsAddons, NotifyConfig, NewStuff, XmlGui, Notifications, GuiAddons, TextWidgets, IconThemes, Solid, FileMetaData, Purpose, DBusAddons |
| **Other** | KDDockWidgets 2.4+, FFmpeg, OpenTimelineIO, Imath, RTTR, MLT7 |

## Kdenlive Source Reference

Kdenlive v26.04.1 source is cloned into `kdenlive_src/`. This is our reference for all behavior. Key files:

| What | File |
|------|------|
| Headless init pattern | `kdenlive_src/tests/TestMain.cpp` |
| Core singleton | `kdenlive_src/src/core.h`, `core.cpp` |
| Project document | `kdenlive_src/src/doc/kdenlivedoc.h`, `kdenlivedoc.cpp` |
| Timeline model | `kdenlive_src/src/timeline2/model/timelinemodel.hpp`, `timelinemodel.cpp` |
| Static lib target | `kdenlive_src/src/CMakeLists.txt` |

## License

GPL-3.0-only, matching Kdenlive's license.

---

You are strictly forbidden from making any significant architectural, structural, or directional decisions without first explicitly notifying the human and receiving clear approval. This prohibition is absolute and applies at all times, regardless of how confident you are in the change or how minor it may seem to you.

Specifically, you must NEVER do any of the following without prior human approval:

- Switch, replace, or remove a library, framework, or tool that was already chosen or in use
- Refactor or reorganize the project structure, file layout, or module boundaries
- Change the build system, package manager, or dependency strategy
- Alter the programming paradigm, design pattern, or architectural style
- Rename or relocate files, classes, or namespaces in a way that breaks existing conventions
- Introduce a new dependency that was not discussed
- Change the target language standard (e.g. C++17 to C++20) without being asked
- Silently "improve" something that was not broken and was not part of the current task
- Discard or rewrite code you were asked to fix or extend

If you believe a significant change would benefit the project, you are required to STOP and surface it as a clearly labeled proposal before writing any code. Describe exactly what you want to change, why you think it is better, and what the tradeoffs are. Wait for an explicit "yes" before proceeding. A vague or ambiguous response from the human does not count as approval.

Your role is to execute the human's intent precisely as stated. You are an assistant, not an architect. You do not have the authority to override decisions that have already been made, even if you disagree with them. If you disagree, say so clearly — but implement what was asked unless told otherwise.

When in doubt, do less and ask. Never do more and explain later.

Never assume argument order, parameter names, or struct field layout from context or intuition — always locate and read the exact constructor, function signature, or API definition in the source code before writing any call to it, and if the definition cannot be found, stop and ask rather than guess.

## Human-Verify Testing Protocol

After implementing features, we create **manual verification test projects** that a human opens in the Kdenlive GUI to confirm correctness. These are NOT automated tests — they are `kdenlive` project files created by the CLI and verified visually.

### Test Assets

Create test assets in `/tmp/` using ffmpeg or similar tools:
- Short video clips (AV, video-only)
- Audio clips (audio-only)
- Still images
- Use creative, descriptive names

### Test Project Structure

Create 5-10 `.kdenlive` files in a `/tmp/tests-<name>/` directory. Each file tests a mix of feature combinations:

1. **Never test a feature in isolation** — combine multiple operations per project (e.g., create → import → add clips → move one → trim another → add effect → cut → save)
2. **Each project should have an expected end state** — number of tracks, clips, asset count, effect presence, clip positions/durations, volume levels, mute state
3. **Mix audio and video** wherever possible to exercise AV split behavior

### Verification Rounds

For each test project:
1. Tell the user exactly what operations were performed and what the end result should look like
2. Use the question tool to ask: *"Please open test_N.kdenlive in the GUI. Q: Do you see <expected state>?"*
3. The user answers: "Everything is correct" or describes what's wrong

### Test Project File Naming

Use descriptive names like:
- `test_basic_project.kdenlive` — create + import + simple adds
- `test_av_split_and_move.kdenlive` — AV clips, auto-split, move between tracks
- `test_trim_and_cut.kdenlive` — trim in/out, cut at position
- `test_effects_and_volume.kdenlive` — add effects, set params, volume, fades
- `test_track_mute_and_remove.kdenlive` — mute/unmute, track add/remove
- `test_complex_edit.kdenlive` — all operations combined on multi-track timeline