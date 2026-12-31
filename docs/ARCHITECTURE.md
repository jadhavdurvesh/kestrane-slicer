# Architecture decision record

## Product boundary

Kestrane owns the product experience: application shell, navigation, project workflow, scene document, printer/filament/process profiles, settings, progress reporting and user-facing diagnostics.

Open-source dependencies provide mature infrastructure behind clear boundaries. The UI must not depend directly on slicing-engine internals.

## Current application flow

```text
Qt 6 application shell
        |
        +---- Profile selectors / build-volume checker
        |
        +---- Object inspector and transform controls
        |
        +---- ModelViewport
                  |
             SceneDocument
                  |
             one scene object
             per imported instance
                  |
            +-----+------+
            |            |
          STL          3MF
       VTK reader   lib3mf adapter
                        |
                  build items and
                  nested components
```

## Scene document

- `SceneDocument` owns the scene object collection and stable per-session object IDs.
- Each object references imported mesh data and stores its name, visibility, display unit, unit-to-millimetre scale, origin offset and editable transform.
- Duplicates share the original mesh through VTK reference counting but have independent transforms and visibility.
- A 3MF build item becomes a selectable scene object. Nested components inside a build item are expanded into that item's mesh with component and build-item transforms applied.
- 3MF coordinates and transforms are normalized to millimetres; STL units remain unresolved until the user selects a unit.
- The viewport owns one VTK actor per scene object. UI operations update the scene document first and then synchronize the corresponding actor.
- Scene-document tests exercise object creation, duplication, transform storage, unit metadata, rename, visibility and removal.

## Profile library

- `ProfileCatalog` stores typed printer, filament and process profiles in a schema-versioned JSON document under Qt's `AppConfigLocation`.
- Writes use `QSaveFile` for atomic replacement. An invalid or unsupported document is rejected without replacing the built-in in-memory profile set.
- The active printer, filament and process profile IDs are stored in the same document and reloaded on startup.
- The starter profile set is generic. It is a convenience for initial workspace setup, not a claim of validated settings for a specific printer or filament supplier.
- Custom profile creation goes through the same field validation and persistence path as built-in profile selection.

## Build-volume validation

- `BuildVolumeValidator` accepts the current scene object collection and the selected rectangular printer profile.
- It evaluates all eight corners of each object's local mesh bounds after non-destructive scale, rotation and translation, then converts the result to millimetres.
- Bounds are checked against the centered X/Y bed dimensions and the Z build height.
- Hidden objects are excluded from the fit check.
- Objects with unresolved units are reported as `UnitsRequired`; STL units are never silently treated as millimetres.
- This is a conservative bounding-box check. Irregular bed areas, exclusion zones, model-to-model collision and detailed mesh/bed intersection tests are future work.

## Current viewport and import

- `ModelViewport` owns the VTK render window, renderer, scene document, actors and reference build plate.
- STL parsing is delegated to `vtkSTLReader`; Kestrane does not implement a second STL parser.
- 3MF package parsing is delegated to lib3mf.
- Model file parsing runs in a worker thread; scene mutation and VTK actor updates happen on the GUI thread.
- Failed imports do not replace the existing scene.
- An imported group is aligned to the reference plate while retaining its internal 3MF build-item placement.
- The reference plate dimensions come from the selected printer profile. It remains a rectangular visual build area.

## Planned application boundaries

```text
Qt UI
 |
Application services / job orchestration
 |------------------------|-----------------------|
Project & profiles     Scene document        Slicing adapter
                           |                       |
                     Import adapters        Selected engine
                     STL / 3MF              (future decision)
                           |                       |
                    VTK / lib3mf           Toolpaths / G-code
```

## Slicing-engine decision

OrcaSlicer and PrusaSlicer are candidates, not yet selected. The first integration should be evaluated as a separate process with structured inputs/outputs before considering in-process linking. This keeps the Qt UI isolated and makes engine upgrades or replacement less disruptive. AGPL-3.0 obligations must be reviewed before selecting or distributing an integrated engine.

## Reliability rules

1. Keep scene state independent from VTK actor instances.
2. Preserve source mesh data when editing instance transforms.
3. Do not discard the previous scene when an import fails.
4. Normalize 3MF units explicitly; never silently infer STL units.
5. Keep large file parsing off the UI thread.
6. Test scene lifecycle, transforms, profile persistence and fit validation.
