# Kestrane Slicer

A Windows-first desktop application for preparing 3D models for FDM printing.

**Product direction:** premium dark UI, dependable open-source foundations, modular engine integration.

## Status: v0.1.0 — application shell

This first version establishes the C++20 / Qt 6 desktop shell, dark theme, three-panel workspace, CMake build and architecture boundaries. It is **not yet a functional slicer**: mesh import, geometry processing, slicing, toolpath generation and G-code export remain future milestones.

## Requirements

- Windows 10/11, 64-bit
- Visual Studio 2022 with Desktop development with C++
- CMake 3.24+
- Qt 6.5+ with Widgets (MSVC 2022 kit)

## Build

From a Visual Studio Developer PowerShell:

```powershell
cmake -S . -B build -DCMAKE_PREFIX_PATH="C:\Qt\6.x.x\msvc2022_64"
cmake --build build --config Release
```

Run the resulting `KestraneSlicer.exe` from the build output directory.

## Architecture

- `src/app`: Qt application shell, window composition and visual theme
- `src/model`: planned project/model document and import pipeline
- `src/geometry`: planned mesh validation, transforms and repair
- `src/slicing`: planned engine adapter and slicing job orchestration
- `src/toolpath`: planned perimeter, infill, support and travel paths
- `src/gcode`: planned dialect handling, validation and export
- `src/profiles`: planned printer, filament and process profiles
- `docs`: architecture decisions, dependency and licensing records

## Engineering rules

1. Do not present placeholder UI as completed slicing functionality.
2. Keep the UI independent from engine-specific classes and data structures.
3. Add regression tests for known models, slicing settings and G-code output.
4. Preserve profiles and settings across upgrades.
5. Pin dependency versions and maintain a licence inventory.
6. Validate generated output and printer-specific settings before export.

## Slicing engine strategy

OrcaSlicer and PrusaSlicer are candidate foundations. Both are AGPL-3.0 projects; using, modifying, linking or distributing their code requires a deliberate licence-compliance plan. The engine is therefore not copied into this initial shell. First investigate a process-based integration and document the selected engine's CLI, supported formats and distribution obligations.

## Roadmap

- [x] Qt/CMake application shell
- [x] Dark three-panel workspace
- [ ] STL / 3MF import
- [ ] Interactive 3D viewport and build plate
- [ ] Printer, filament and process profiles
- [ ] Slicing engine adapter
- [ ] Layer and toolpath preview
- [ ] G-code export and validation
- [ ] Windows packaging, installer and update strategy
