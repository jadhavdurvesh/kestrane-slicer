# Architecture decision record

## Product boundary

Kestrane owns the product experience: application shell, navigation, project workflow, scene document, printer profiles, settings, progress reporting and user-facing diagnostics.

Open-source dependencies provide mature infrastructure behind clear boundaries. The UI must not depend directly on slicing-engine internals.

## Current application flow

```text
Qt 6 application shell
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
- Each object references immutable imported mesh data and stores its own name, visibility, display unit, origin offset and editable transform.
- Duplicates share the original mesh through VTK reference counting but have independent transforms and visibility.
- A 3MF build item becomes a selectable scene object. Nested components inside a build item are expanded into that item's mesh with component and build-item transforms applied.
- 3MF coordinates and transforms are normalized to millimetres; STL units remain unspecified and are displayed as model units.
- The viewport owns one VTK actor per scene object. UI operations update the scene document first and then synchronize the corresponding actor.
- Scene-document tests exercise object creation, duplication, transform storage, rename, visibility and removal.

## Current viewport and import

- `ModelViewport` owns the VTK render window, renderer, scene document, actors and reference build plate.
- STL parsing is delegated to `vtkSTLReader`; Kestrane does not implement a second STL parser.
- 3MF package parsing is delegated to lib3mf.
- Model file parsing runs in a worker thread; scene mutation and VTK actor updates happen on the GUI thread.
- Failed imports do not replace the existing scene.
- An imported group is aligned to the reference plate while retaining its internal 3MF build-item placement. Additional imported groups are placed alongside the current scene.
- The 220 × 220 reference plate is illustrative until printer profiles are implemented.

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
6. Test scene lifecycle, transforms and import behavior with regression fixtures.
