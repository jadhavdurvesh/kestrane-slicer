# Kestrane Slicer

A Windows-first desktop application for preparing 3D models for FDM printing.

**Product direction:** premium dark UI, dependable open-source foundations, and a custom Kestrane experience.

## Status: v0.2.0 — STL model workspace

The application now uses **VTK** for the embedded 3D viewport and STL mesh reader. Kestrane owns the desktop workflow and visual design; VTK provides established rendering, camera interaction and STL parsing.

### Implemented

- C++20 / Qt 6 desktop application shell
- VTK-powered Qt OpenGL viewport
- ASCII and binary STL import through VTK's STL reader
- File picker and Ctrl+O shortcut
- Drag-and-drop STL import
- Reference build plate with grid
- Trackball camera interaction (orbit, pan and zoom)
- Automatic centring in X/Y and placement on the reference plate
- Vertex, triangle and bounding-box summary
- Invalid/empty mesh checks and user-facing import errors
- Sample model at `samples/cube.stl`

### Not implemented yet

- 3MF import (planned via lib3mf)
- Multiple models, object selection and transform gizmos
- Mesh repair and printability analysis
- Printer, filament and process profiles
- Slicing, toolpath preview and G-code export

The reference plate is a visual aid only. It is **not** a configured printer build volume. STL files do not define physical units, so dimensions are displayed as model units and are not silently assumed to be millimetres.

## Open-source foundations

| Component | Role | Licence |
|---|---|---|
| Qt 6 | Desktop UI and application framework | Review the selected Qt modules and distribution model before release |
| VTK 9.3 | Qt OpenGL viewport, rendering and STL reader | BSD-3-Clause |
| vcpkg | Reproducible dependency acquisition | MIT |

Dependency versions are selected through the pinned vcpkg baseline in `vcpkg.json`. Third-party code is not copied into the repository; the dependency manager obtains and builds it.

## Windows build

Requirements:
- Windows 10/11, 64-bit
- Visual Studio 2022 with the Desktop development with C++ workload
- CMake 3.24+
- Git

Install vcpkg once:

```powershell
git clone https://github.com/microsoft/vcpkg "$env:USERPROFILE\vcpkg"
& "$env:USERPROFILE\vcpkg\bootstrap-vcpkg.bat"
$env:VCPKG_ROOT = "$env:USERPROFILE\vcpkg"
```

From the repository root, configure and build:

```powershell
cmake --preset windows-vcpkg
cmake --build --preset windows-release
```

The first configure will ask vcpkg to build the Qt and VTK dependencies. It may take longer than subsequent builds. To build without presets:

```powershell
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" -DVCPKG_TARGET_TRIPLET=x64-windows
cmake --build build --config Release
```

## Test the viewport

After a successful build, run `KestraneSlicer.exe`, then open `samples/cube.stl`. You can also drag that file onto the application window.

Default VTK trackball-camera controls:
- Left mouse drag: orbit
- Middle mouse drag: pan
- Mouse wheel: zoom

## Architecture

- `src/app`: Qt application shell, window composition and visual theme
- `src/viewport`: VTK-backed model viewport and reference build plate
- `src/model`: planned project/model document and multi-object import pipeline
- `src/geometry`: planned mesh validation, transforms and repair
- `src/slicing`: planned adapter to a mature slicing engine
- `src/toolpath`: planned preview data structures
- `src/gcode`: planned output validation and export
- `src/profiles`: planned printer, filament and process profiles
- `docs`: architecture, dependency licensing and roadmap

## Engineering rules

1. Prefer maintained open-source foundations over reimplementing complex infrastructure.
2. Keep Kestrane's UI independent from engine-specific classes and data structures.
3. Pin dependency versions and keep a third-party licence inventory.
4. Add regression fixtures for mesh import, geometry and G-code output.
5. Never label placeholder behaviour as a working feature.
6. Do not infer STL units; require an explicit scale/profile decision.
7. Keep failed imports from replacing a previously loaded valid model.

## Slicing-engine strategy

OrcaSlicer and PrusaSlicer remain candidates for the slicing foundation. Both are AGPL-3.0 projects, so engine integration and distribution must be evaluated carefully before code is linked, modified or shipped. The engine adapter is intentionally not included in this milestone.
