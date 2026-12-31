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
- [ ] First successful Windows CI build verification
- [ ] Regression fixtures for 3MF import, transforms and units

## v0.4.0 — model workspace completion
- [ ] Preserve separate objects in the scene
- [ ] Object list and selection
- [ ] Move, rotate and scale tools
- [ ] Fit-to-view and standard camera views
- [ ] Printer-specific build-volume definitions
- [ ] 3MF material and colour visualization
- [ ] Mesh validation and repair feedback

## v0.5.0 — print configuration
- [ ] Printer profile data model
- [ ] Filament profiles
- [ ] Process profiles
- [ ] Profile persistence and migration

## v0.6.0 — slicing foundation
- [ ] Engine comparison and licence review
- [ ] Slicing-engine adapter
- [ ] Asynchronous jobs, cancellation and progress
- [ ] Structured diagnostics and regression fixtures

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
