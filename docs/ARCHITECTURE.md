# Architecture decision record

## Product boundary

Kestrane owns the product experience: application shell, navigation, print workflow, project documents, printer profiles, settings, progress reporting and user-facing diagnostics.

Open-source dependencies provide mature infrastructure behind clear boundaries. The UI must not depend directly on slicer-engine internals.

## Current application flow

```text
Qt 6 application shell
        |
        +---- Kestrane workspace and inspector
        |
        +---- ModelViewport
                  |
             VTK Qt widget
                  |
             VTK renderer
                  |
             vtkSTLReader
```

## Current viewport

- `ModelViewport` owns the VTK render window, renderer, model actor and reference build plate.
- STL parsing is delegated to `vtkSTLReader`; Kestrane does not implement a second STL parser.
- The imported mesh is copied into Kestrane's model data object before the reader is released.
- The model is centred in X/Y and translated so its lowest Z coordinate rests on the reference plate.
- STL units are unspecified by the file format; the UI labels dimensions as model units.
- The 220 × 220 reference plate is illustrative until printer profiles are implemented.

## Planned application boundaries

```text
Qt UI
 |
Application services / job orchestration
 |------------------------|-----------------------|
Project & profiles     Model document        Slicing adapter
                           |                       |
                     Import adapters        Selected engine
                     STL / 3MF              (future decision)
                           |                       |
                    VTK / lib3mf           Toolpaths / G-code
```

## Slicing-engine decision

OrcaSlicer and PrusaSlicer are candidates, not yet selected. The first integration should be evaluated as a separate process with structured inputs/outputs before considering in-process linking. This keeps the Qt UI isolated and makes engine upgrades or replacement less disruptive. AGPL-3.0 obligations must be reviewed before selecting or distributing an integrated engine.

## Reliability rules

1. Treat external libraries as pinned dependencies with recorded licences.
2. Never block the UI thread with long-running import or slicing tasks.
3. Validate data at boundaries and display actionable errors.
4. Preserve the last successfully loaded model when a new import fails.
5. Test against known reference models and compare stable output metadata.
6. Keep unit handling explicit; do not silently interpret STL coordinates as millimetres.
