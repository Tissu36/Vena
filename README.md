# XYRONITE

XYRONITE is a Windows desktop companion for browsing a local cosmetic catalogue, assembling a local outfit preview, and saving/loading named outfit presets.

> The repository is named **Vena**. The application identity is **XYRONITE**.

## Current implementation

- Native Windows desktop application (C++20 / Win32).
- Searchable demo cosmetic library.
- Outfit slots: Outfit, Back Bling, Pickaxe, and Emote.
- One selected item per category in the local outfit preview.
- Save and load named presets under `%LOCALAPPDATA%\\XYRONITE\\presets.txt`.
- Saving an existing preset name replaces that preset.
- Windows x64 Release build through GitHub Actions, with an executable smoke check and downloadable build artifact.

The built-in catalogue currently contains **demo placeholders**, not a complete or official Fortnite cosmetics feed. A catalogue import/feed and richer visual previews are future work.

## Build

Requirements: Windows 10/11, Visual Studio 2022 C++ workload, and CMake.

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
```

The CI workflow runs the same configure/build steps and checks that `build/Release/XYRONITE.exe` exists and is a plausible executable size.

## Fortnite integration boundary

XYRONITE currently manages local catalogue data and local presets only. It does not unlock cosmetics on Epic accounts, alter Fortnite's servers, modify protected game files, or inject into the live game process. Only Fortnite's own services can grant server-recognized cosmetics and synchronize appearances to other players.

## Repository layout

```text
Vena/
├── .github/workflows/windows-build.yml
├── CMakeLists.txt
├── README.md
├── data/cosmetics.json
└── src/
    ├── app.rc
    └── main.cpp
```
