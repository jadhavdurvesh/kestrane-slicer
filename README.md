# Kestrane Slicer

A Windows-first desktop application for preparing 3D models for FDM printing.

**Product direction:** a premium dark desktop experience built on mature open-source geometry and file-format foundations.

## Status: v0.6.0 — external slicing process foundation

Kestrane uses **Qt 6** for the desktop UI, **VTK** for 3D rendering and STL parsing, and **lib3mf** for 3MF package import. Kestrane owns the scene document, profile library, object workflow, transforms and slicing-job lifecycle; the libraries provide geometry and file-format infrastructure.

### Implemented

- C++20 / Qt 6 desktop application shell
- VTK-powered Qt OpenGL viewport and profile-sized reference build plate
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
- Printer, filament and process profile selectors
- Generic starter profiles for two rectangular build volumes, PLA/PETG/ABS filaments and Standard/Fine/Draft processes
- Add, edit and delete custom printer, filament and process profiles
- Protect the last profile in each category and roll back in-memory changes if an atomic save fails
- Versioned JSON profile library with atomic file replacement
- Last-used printer, filament and process profile selections are saved
- Printer profile updates the reference build plate dimensions
- Build-volume validation checks transformed mesh bounds against bed width, bed depth and maximum height
- Explicit STL unit selection (mm, cm, inches or metres); unknown STL units are never silently assumed to be millimetres
- Scene-document, profile/build-volume, and slicing-process runner regression tests
- Engine-neutral asynchronous external-process runner using QProcess
- Separate stdout/stderr line capture, process exit validation, expected-output verification and cancellation
- Fake-engine regression tests for success, non-zero exit, missing output and cancellation
- Slicing-engine evaluation record with an OrcaSlicer CLI prototype recommendation pending legal and Windows validation

### Current limitations

- The reference bed uses a rectangular outline; irregular bed shapes and exclusion zones are not supported.
- Build-volume checks use the transformed mesh bounding box, which is conservative for rotated non-box-shaped geometry.
- Printer, filament and process profiles currently provide configuration data and UI selection; they do not yet configure a slicing engine.
- Built-in filament temperatures and process values are generic starting presets. Calibrate them for the actual printer, material and supplier before using them for a print.
- 3MF build items are separate scene objects, but nested components within a single build item remain combined into that item's mesh.
- Per-face colours, material assignments, textures and beam-lattice visualization are not implemented.
- No real slicing engine is selected, configured or bundled. The process runner is only an integration foundation; it does not slice models.
- Slicing, toolpath preview and G-code export are not implemented.
- Installer packaging and Qt platform-plugin deployment remain future work.

## Profile library

On first launch, Kestrane creates a profile library at Qt's `QStandardPaths::AppConfigLocation`, under:

```text
profiles/profile-library.json
```

The JSON document uses schema version 1 and stores printer, filament and process profiles together with the selected profile IDs. Writes use `QSaveFile` so an interrupted save does not replace the previous library with a partially written file.

The `+`, **Edit** and **Delete** controls beside the three selectors manage custom profiles. The last profile in each category is protected from deletion. The JSON file can also be backed up or edited manually while Kestrane is closed. Invalid JSON or unsupported schema versions are rejected; the in-memory built-in presets are retained.

## External slicing process foundation

Kestrane currently provides a generic asynchronous `QProcess` runner. It captures stdout and stderr, passes arguments without a shell, supports cancellation, and checks process exit status and expected output files.

No slicing engine is bundled or invoked yet. OrcaSlicer is the first CLI prototype candidate, with PrusaSlicer retained as an alternative. Both, along with CuraEngine, currently report AGPL-3.0. See `docs/SLICING_ENGINE_EVALUATION.md` for the comparison and the licence/distribution gate. The Slice button remains disabled until a real adapter has passed Windows integration and G-code validation tests.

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
- configures and builds the Release application and test executables;
- runs CTest, verifies the executable and uploads the Windows build output.

Open the repository's **Actions** tab to inspect build logs and download the `KestraneSlicer-Windows-x64` artifact. It is a CI build output, not a packaged installer.

## Test the workspace

After a successful build, run `KestraneSlicer.exe`, then open `samples/cube.stl` or a 3MF model. Every 3MF build item appears as a separate object in the Objects list. Select an object to edit its transform, duplicate it, rename it, hide/show it, or delete it.

Choose a printer profile to update the reference bed. Choose a filament and process profile to set the active configuration data. Use **Check build volume** to inspect object fit. For STL, select the physical unit in the Model Units control before expecting a valid fit result.

Default VTK trackball-camera controls:
- Left mouse drag: orbit
- Middle mouse drag: pan
- Mouse wheel: zoom
- Use **Fit view** to frame the current scene

## Architecture

- `src/app`: Qt application shell, object inspector, profile selectors and visual theme
- `src/model`: Kestrane-owned scene document and per-object transforms
- `src/viewport`: VTK actors, selection feedback, camera and reference build plate
- `src/import`: STL and 3MF import adapters
- `src/profiles`: versioned profile library and build-volume validation
- `src/geometry`: planned mesh validation and repair
- `src/slicing`: planned adapter to a mature slicing engine
- `src/toolpath`: planned preview data structures
- `src/gcode`: planned output validation and export
- `tests`: scene-document, profile persistence and build-volume regression tests
- `docs`: architecture, dependency licensing, profile schema and roadmap

## Engineering rules

1. Prefer maintained open-source foundations over reimplementing complex infrastructure.
2. Keep Kestrane's UI independent from engine-specific classes and data structures.
3. Pin dependency versions and keep a third-party licence inventory.
4. Add regression fixtures for mesh import, geometry and G-code output.
5. Never label placeholder behaviour as a working feature.
6. Do not infer STL units; require an explicit scale/profile decision.
7. Keep failed imports from replacing the last valid scene.
8. Validate build-volume changes against the selected printer profile.

## External slicing process foundation

Kestrane includes an engine-neutral `QProcess` runner that captures stdout/stderr, supports cancellation and checks output files. No actual slicing engine is configured or bundled yet. The Slice button remains disabled until a real adapter is tested.

See `docs/SLICING_ENGINE_EVALUATION.md` for the comparison and prototype decision.

## Slicing-engine strategy

OrcaSlicer and PrusaSlicer remain candidates for the slicing foundation. Both are AGPL-3.0 projects, so engine integration and distribution must be evaluated carefully before code is linked, modified or shipped. The engine adapter is intentionally not included in this milestone.
