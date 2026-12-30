# Kestrane Slicer

A Windows-first desktop application for preparing 3D models for FDM printing.

**Product direction:** premium dark UI, dependable open-source foundations, and a custom Kestrane experience.

## Status: v0.3.0 — STL and 3MF model workspace

Kestrane uses **VTK** for the embedded 3D viewport and STL rendering, and **lib3mf** for reading 3MF packages. Kestrane owns the desktop workflow and visual design; the underlying libraries provide established geometry and file-format infrastructure.

### Implemented

- C++20 / Qt 6 desktop application shell
- VTK-powered Qt OpenGL viewport
- ASCII and binary STL import through VTK
- 3MF package import through lib3mf
- 3MF build-item placement transforms
- Recursive expansion of 3MF component objects
- 3MF model units converted to millimetres
- File picker, Ctrl+O and drag-and-drop import
- Reference build plate with grid
- Trackball camera interaction (orbit, pan and zoom)
- Automatic centring in X/Y and placement on the reference plate
- Vertex, triangle and bounding-box summary
- Invalid/empty mesh checks and user-facing import errors
- Sample STL at `samples/cube.stl`

### Current limitations

- A 3MF file's build items are flattened into one viewport mesh; object-level selection is not implemented yet.
- Per-face colours, material assignments, textures and beam-lattice geometry are not currently shown.
- Non-mesh object types outside mesh/component objects are reported as unsupported.
- Printer, filament and process profiles are not implemented.
- Slicing, toolpath preview and G-code export are not implemented.

The reference plate is a visual aid only. It is **not** a configured printer build volume. STL files do not define physical units, so STL dimensions are displayed as model units and are not silently assumed to be millimetres. 3MF units are defined by the model and normalized to millimetres during import.

## Open-source foundations

| Component | Role | Licence |
|---|---|---|
| Qt 6 | Desktop UI and application framework | Review selected Qt modules and distribution model before release |
| VTK 9.3 | Qt OpenGL viewport, rendering and STL reader | BSD-3-Clause |
| lib3mf 2.5.0 | 3MF parsing, model resources and transforms | BSD-2-Clause |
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

From the repository root, configure and build:

```powershell
cmake --preset windows-vcpkg
cmake --build --preset windows-release
```

The first configure builds Qt, VTK and lib3mf dependencies and may take a while. Subsequent builds can reuse vcpkg's binary cache. To build without presets:

```powershell
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" -DVCPKG_TARGET_TRIPLET=x64-windows
cmake --build build --config Release
```

## GitHub Actions CI

The repository includes `.github/workflows/windows-ci.yml`. It:
- runs on pushes to `main` and `feature/**`, pull requests targeting `main`, and manual dispatch;
- bootstraps the vcpkg commit pinned by the manifest baseline;
- caches vcpkg binary packages;
- configures and builds the Release target on Windows Server 2022;
- uploads the executable and adjacent runtime DLLs as a build artifact.

Open the repository's **Actions** tab to inspect the Windows build log and download the `KestraneSlicer-Windows-x64` artifact. The artifact is a CI build output; full installer packaging and Qt platform-plugin deployment are still future work.

## Test the viewport

After a successful build, run `KestraneSlicer.exe`, then open `samples/cube.stl` or a 3MF model. You can also drag a supported file onto the application window.

Default VTK trackball-camera controls:
- Left mouse drag: orbit
- Middle mouse drag: pan
- Mouse wheel: zoom

## Architecture

- `src/app`: Qt application shell, window composition and visual theme
- `src/viewport`: VTK-backed model viewport and reference build plate
- `src/import`: lib3mf adapter that converts 3MF build items into VTK mesh data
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
