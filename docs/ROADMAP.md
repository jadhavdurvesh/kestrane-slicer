# Roadmap

## v0.1.0 — application foundation
- [x] Qt/CMake application shell
- [x] Dark three-panel workspace
- [x] Initial architecture and dependency policy

## v0.2.0 — STL model workspace
- [x] vcpkg manifest and pinned dependency baseline
- [x] VTK Qt OpenGL viewport
- [x] STL import through VTK
- [x] Drag-and-drop and Ctrl+O file opening
- [x] Reference build plate and grid
- [x] Camera orbit, pan and zoom
- [x] Model centring and placement on the reference plate
- [x] Vertex, triangle and bounding-box summary
- [x] Sample cube STL

## v0.3.0 — 3MF workspace and Windows CI
- [x] lib3mf dependency integration
- [x] 3MF build-item import
- [x] Nested component-object expansion
- [x] Build-item and component transforms
- [x] Convert 3MF model units to millimetres
- [x] STL and 3MF file picker and drag-and-drop
- [x] Windows GitHub Actions build workflow
- [x] vcpkg binary cache in CI
- [ ] First successful Windows CI build verification for the base workspace
- [ ] Regression fixtures for real-world 3MF imports, transforms and units

## v0.4.0 — multi-object model workspace
- [x] Kestrane-owned scene document with stable object IDs
- [x] Preserve separate 3MF build items as individual scene objects
- [x] Object list and selection feedback
- [x] Duplicate, rename, hide/show and delete objects
- [x] Independent non-destructive position, rotation and scale values
- [x] Fit-to-view control
- [x] Scene-document lifecycle and transform tests
- [ ] Windows CI build and test verification
- [ ] Interactive application smoke test with multi-object STL/3MF fixtures

## v0.5.0 — printer and print configuration foundations
- [x] Typed printer, filament and process profile models
- [x] Generic starter profiles
- [x] Custom printer, filament and process profile creation, editing and deletion
- [x] Versioned JSON profile library with atomic writes
- [x] Persist active printer, filament and process profile selections
- [x] Profile-driven reference build plate dimensions
- [x] Explicit STL unit selection, with no unit inference
- [x] Transformed build-volume validation (X, Y and Z)
- [x] Profile and build-volume regression tests
- [ ] Windows CI build and CTest verification
- [ ] Schema migration and non-rectangular build volumes

## v0.6.0 — slicing integration foundation
- [x] Compare external engine candidates and record licence/CLI considerations
- [x] Engine-neutral asynchronous process runner
- [x] Capture stdout/stderr and validate exit code/output file
- [x] Cancellation and fake-process regression tests
- [ ] Legal/distribution model approval for selected engine
- [ ] Pin and test a Windows engine release
- [ ] Real engine adapter and printer/filament/process settings mapping
- [ ] Progress protocol adapter and job diagnostics
- [ ] End-to-end sample model G-code verification

## v0.7.0 — preview and export
- [ ] Layer preview
- [ ] Toolpath visualization
- [ ] G-code export
- [ ] Output validation

## v1.0.0 — production readiness
- [ ] Windows installer and runtime deployment
- [ ] Crash reporting and diagnostic logs
- [ ] Update strategy
- [ ] Compatibility matrix and release tests
