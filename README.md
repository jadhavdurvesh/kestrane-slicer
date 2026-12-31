# Kestrane Slicer

A Windows-first desktop application for preparing 3D models for FDM printing.

**Product direction:** a premium dark desktop experience built on mature open-source geometry and file-format foundations.

## Status: v0.4.0 — multi-object model workspace

Kestrane uses **Qt 6** for the desktop UI, **VTK** for 3D rendering and STL parsing, and **lib3mf** for 3MF package import. Kestrane owns the scene document, object workflow and transforms; the libraries provide geometry and file-format infrastructure.

### Implemented

- C++20 / Qt 6 desktop application shell
- VTK-powered Qt OpenGL viewport and reference build plate
- ASCII and binary STL import through VTK
- 3MF build-item import through lib3mf
- Separate scene object for each 3MF build item; nested components are expanded with their transforms applied
- 3MF model units converted to millimetres
- STL and 3MF file picker, Ctrl+O and drag-and-drop
- Background-thread model parsing with GUI-thread scene updates
- Kestrane-owned scene document with stable per-session object IDs
- Object selection and selected-object viewport highlighting
- Duplicate, rename, hide/show and delete object actions
- Non-destructive per-object position, rotation and scale controls
- Duplicates share mesh data but keep independent transforms
- Imported groups retain their relative 3MF placement; additional imports are positioned beside the current scene
- Per-object units, vertex/triangle counts and transformed bounds
- Scene document tests for object lifecycle, transform storage, duplication and visibility
- Windows GitHub Actions Release build and test workflow

### Current limitations

- Nested components inside one 3MF build item are combined into that build item's mesh; individual nested component selection is not yet available.
- Per-face colours, material assignments, textures and beam-lattice visualization are not implemented.
- STL files do not define physical units; dimensions are shown as model units and no unit is assumed.
- The reference plate is illustrative only until a printer profile is selected.
- Printer, filament and process profiles are not implemented.
- Slicing, toolpath preview and G-code export are not implemented.
- Installer packaging and Qt platform-plugin deployment remain future work.

## Open-source foundations

| Component | Role | Licence |
|---|---|---|
| Qt 6 | Desktop UI and application framework | Review selected Qt modules and distribution model before release |
| VTK 9.3 | Viewport, rendering and STL reader | BSD-3-Clause |
| lib3mf 2.5.0 | 3MF parsing and model resources | BSD-2-Clause |
| vcpkg | Reproducible dependency acquisition | MIT |

Dependency versions are selected through the pinned vcpkg baseline in `vcpkg.json`. Third-party source is not copied into the repository; vcpkg obtains and builds it.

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

From the repository root, configure, build and run tests:

```powershell
cmake --preset windows-vcpkg
cmake --build --preset windows-release
ctest --test-dir build -C Release --output-on-failure
```

The first configure builds Qt, VTK and lib3mf dependencies. vcpkg's binary cache is used by CI to reduce repeat build time.

## GitHub Actions CI

The Windows workflow:
- runs on pushes to `main`, pull requests targeting `main` or a feature branch, and manual dispatch;
- bootstraps the vcpkg commit pinned by the manifest baseline;
- caches vcpkg binary packages;
- configures and builds the Release application and scene-document tests;
- runs CTest and verifies the executable;
- uploads the Windows build output as an artifact.

Open the repository's **Actions** tab to inspect build logs and download the `KestraneSlicer-Windows-x64` artifact. It is a CI build output, not a packaged installer.

## Test the workspace

After a successful build, run `KestraneSlicer.exe`, then open `samples/cube.stl` or a 3MF model. Every 3MF build item appears as a separate object in the Objects list. Select an object to edit its transform, duplicate it, rename it, hide/show it, or delete it.

Default VTK trackball-camera controls:
- Left mouse drag: orbit
- Middle mouse drag: pan
- Mouse wheel: zoom
- Use **Fit view** to frame the current scene

## Architecture

- `src/app`: Qt application shell, object inspector and visual theme
- `src/model`: Kestrane-owned scene document and per-object transforms
- `src/viewport`: VTK actors, selection feedback, camera and reference build plate
- `src/import`: STL and 3MF import adapters
- `src/geometry`: planned mesh validation and repair
- `src/slicing`: planned adapter to a mature slicing engine
- `src/toolpath`: planned preview data structures
- `src/gcode`: planned output validation and export
- `src/profiles`: planned printer, filament and process profiles
- `tests`: scene-document regression tests
- `docs`: architecture, dependency licensing and roadmap

## Engineering rules

1. Prefer maintained open-source foundations over reimplementing complex infrastructure.
2. Keep Kestrane's UI independent from engine-specific classes and data structures.
3. Pin dependency versions and keep a third-party licence inventory.
4. Add regression fixtures for mesh import, geometry and G-code output.
5. Never label placeholder behaviour as a working feature.
6. Do not infer STL units; require an explicit scale/profile decision.
7. Keep failed imports from replacing the last valid scene.

## Slicing-engine strategy

OrcaSlicer and PrusaSlicer remain candidates for the slicing foundation. Both are AGPL-3.0 projects, so engine integration and distribution must be evaluated carefully before code is linked, modified or shipped. The engine adapter is intentionally not included in this milestone.
