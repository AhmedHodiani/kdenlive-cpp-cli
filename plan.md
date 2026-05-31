# plan.md — Kdenlive C++ CLI Implementation Plan

## Decision: Option A — Build Inside Kdenlive's Source Tree

After analyzing Kdenlive's architecture, we discovered that **Kdenlive already supports headless operation** through three existing paths:
- `--render` CLI mode in `main.cpp`
- 30+ test files using Catch2 framework
- A fuzzer

All three demonstrate that `Core`, `KdenliveDoc`, and `TimelineModel` work without `MainWindow`.

## Architecture Summary

```
Our CLI (main.cpp)
  └── Links against kdenliveLib (Kdenlive's static library)
  └── Calls Core::build(testMode=true)
  └── Calls MltConnection::construct()
  └── Calls pCore->initHeadless(url) or manually constructs KdenliveDoc + TimelineModel
  └── Uses Kdenlive's own classes for ALL operations
```

### Minimum Headless Initialization (from Kdenlive test suite)

```cpp
QApplication app(argc, argv);           // Required for signals/slots
Mlt::Factory::init(repoPath);           // Initialize MLT
Core::build(packageType, true);         // testMode=true, no MainWindow
MltConnection::construct(QString());    // MLT connection
pCore->projectItemModel()->buildPlaylist(QUuid());

// Then for project operations:
KdenliveDoc document(undoStack);        // No MainWindow needed
pCore->projectManager()->testSetDocument(&document);
std::shared_ptr<TimelineItemModel> tim = KdenliveTests::createTimelineModel(uuid, undoStack);
pCore->projectManager()->testSetActiveTimeline(timeline);

// Now we can call:
// tim->requestTrackInsertion(position, id, name, audioTrack)
// tim->requestTrackDeletion(trackId)
// tim->addTrackEffect(trackId, effectId)
// etc.
```

## Kdenlive's Build Structure

**Static library:** `kdenliveLib` (all ~300 source files)
**Executable:** `kdenlive` (thin wrapper, links kdenliveLib)

We add: **`kdenlive-cpp-cli`** (our CLI, also links kdenliveLib)

## Dependencies (inherited from kdenliveLib)

Our CLI doesn't declare these — Kdenlive's CMake handles them:

| Category | Dependencies |
|----------|-------------|
| **Qt6** | Core, Widgets, Svg, Quick, QuickControls2, Concurrent, QuickWidgets, Multimedia, MultimediaWidgets, NetworkAuth, SvgWidgets, Xml, Test |
| **KDE Frameworks 6** | I18n, Archive, Bookmarks, Codecs, CoreAddons, Config, ConfigWidgets, KIO, WidgetsAddons, NotifyConfig, NewStuff, XmlGui, Notifications, GuiAddons, TextWidgets, IconThemes, Solid, FileMetaData, Purpose, DBusAddons |
| **Other** | KDDockWidgets 2.4+, FFmpeg, OpenTimelineIO, Imath, RTTR, MLT7 |

## What We Need on Our System

Everything listed above must be installed. On CachyOS (Arch-based), most are available via pacman. Some may need AUR.

## Implementation Steps

### Phase 1: Build Integration
1. [ ] Check which Kdenlive build dependencies are installed
2. [ ] Install missing dependencies
3. [ ] Verify Kdenlive builds successfully from source
4. [ ] Add our CLI target to Kdenlive's `src/CMakeLists.txt`
5. [ ] Build our CLI, verify it links against kdenliveLib

### Phase 2: Headless Core
1. [ ] Implement minimal `main.cpp` with headless initialization
2. [ ] Verify `Core::build(testMode=true)` + `MltConnection::construct()` works
3. [ ] Verify `KdenliveDoc` can be created/opened without GUI
4. [ ] Verify `TimelineModel` can be manipulated without GUI

### Phase 3: Commands
1. [ ] `create` — use `KdenliveDoc::createEmptyDocument()` directly
2. [ ] `add-track` — use `TimelineModel::requestTrackInsertion()` directly
3. [ ] `remove-track` — use `TimelineModel::requestTrackDeletion()` directly
4. [ ] `list-profiles` — use `ProfileRepository::getAllProfiles()` directly
5. [ ] Verify each command's output opens correctly in Kdenlive GUI

### Phase 4: Testing
1. [ ] Automated tests using same pattern as Kdenlive's test suite
2. [ ] Generate project with CLI, verify with Kdenlive GUI
3. [ ] Round-trip tests: create → modify → save → reload → verify

## Current State

- [x] Kdenlive v26.04.1 source cloned to `kdenlive_src/`
- [x] Architecture research complete
- [x] Headless initialization path identified
- [x] Decision made: Option A (build inside Kdenlive source tree)
- [ ] Build dependencies installed
- [ ] Kdenlive builds from source
- [ ] CLI target added to Kdenlive's CMake
- [ ] CLI implementation

## Key Kdenlive Source References

| What | Where |
|------|-------|
| Headless init | `src/main.cpp` lines 396-476 (render mode) |
| Test init | `tests/TestMain.cpp` |
| Core singleton | `src/core.h`, `src/core.cpp` |
| Project document | `src/doc/kdenlivedoc.h`, `src/doc/kdenlivedoc.cpp` |
| Timeline model | `src/timeline2/model/timelinemodel.hpp`, `src/timeline2/model/timelinemodel.cpp` |
| Track insertion | `TimelineModel::requestTrackInsertion()` at `src/timeline2/model/timelinemodel.cpp:4866` |
| Track deletion | `TimelineModel::requestTrackDeletion()` at `src/timeline2/model/timelinemodel.cpp:4975` |
| Create empty doc | `KdenliveDoc::createEmptyDocument()` at `src/doc/kdenlivedoc.cpp:455` |
| Static lib target | `src/CMakeLists.txt` — `add_library(kdenliveLib STATIC ...)` |
| Export header | `src/kdenlivecore_export.h` (exists but commented out on classes) |
| Build structure | `src/CMakeLists.txt` — `add_executable(kdenlive ...)` + `target_link_libraries(kdenlive kdenliveLib)` |
