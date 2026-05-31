# kdenlive-cpp-cli

Headless CLI for Kdenlive project files. Links against Kdenlive's own `kdenliveLib` — no re-implementation, just calls existing APIs.

## Build

```bash
# Clone Kdenlive source (if not already present)
git clone --depth 1 --branch v26.04.1 https://github.com/KDE/kdenlive.git kdenlive_src

# Configure and build
mkdir build && cd build
cmake ../kdenlive_src -DCMAKE_BUILD_TYPE=Release
cmake --build . --target kdenlive-cpp-cli -j$(nproc)
```

The binary is at `build/bin/kdenlive-cpp-cli`.

## Dependencies

All inherited from Kdenlive. On Arch/CachyOS:

```bash
sudo pacman -S qt6-base qt6-svg qt6-declarative qt6-multimedia qt6-networkauth qt6-5compat \
  extra-cmake-modules kio kiconthemes knotifications knewstuff kfilemetadata solid purpose \
  ktextwidgets kguiaddons kconfigwidgets kbookmarks kcodecs karchive knotifyconfig kdbusaddons \
  kddockwidgets ffmpeg opentimelineio imath mlt
```