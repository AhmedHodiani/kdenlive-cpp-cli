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
