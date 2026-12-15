# XYRONITE

A Windows desktop companion for browsing Fortnite cosmetics, assembling outfit previews, and managing local presets.

> The GitHub repository remains **Vena**; the application and internal project name are **XYRONITE**.

## Project status

This repository is the clean starting point for XYRONITE. The current foundation is intentionally limited to launcher-side features that can be implemented and verified independently of Fortnite's live services.

## Planned components

- **Launcher UI** — native Windows desktop shell.
- **Cosmetic catalogue** — searchable catalogue backed by versioned data.
- **Locker and preview** — browse cosmetics and assemble an outfit preview.
- **Preset manager** — save, load, rename, and delete local outfit presets.
- **Update service** — check signed release metadata and install published launcher updates.
- **Game launch** — launch the locally installed Fortnite client through its normal installed entry point.

## Important integration boundary

The launcher can display cosmetics and manage local outfit presets. A local client cannot grant server-recognized cosmetics or force other players to see unsupported outfits; those appearances require Fortnite's own service-side support. XYRONITE will not modify protected game files or inject into the live game process.

## Build target

- Windows 10/11
- C++20
- MSVC
- CMake

## Repository layout

```text
Vena/
├── CMakeLists.txt
├── README.md
├── .gitignore
├── data/
│   └── cosmetics.json
└── src/
    └── main.cpp
```

## Build

Open an x64 Native Tools Command Prompt for Visual Studio:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
```

The first commit establishes the project identity and a minimal native launcher shell. Features will be added in small, buildable increments.
