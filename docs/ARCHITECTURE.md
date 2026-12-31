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

## Scene and profile layers

- `SceneDocument` owns stable per-session object IDs, independent transforms, visibility and unit metadata.
- Duplicates share imported mesh data but own independent instance state.
- `ProfileCatalog` owns typed printer, filament and process profiles in a schema-versioned JSON file with atomic writes.
- `BuildVolumeValidator` checks transformed object bounds against the current rectangular printer profile and rejects unresolved units.

## Slicing boundary

```text
MainWindow / job UI
        |
Slicing job coordinator
        |
Engine-specific adapter
        |
SlicingEngineRunner (QProcess)
        |
External engine executable
        |
G-code / sliced project / diagnostics
```

- `SlicingEngineRunner` is engine-neutral. It launches the explicitly configured executable and argument vector with `QProcess`, not a shell.
- It streams stdout and stderr line events, emits one completion result, checks the exit status and can verify an expected output file.
- Cancellation requests graceful termination and then kills a process that does not stop.
- The runner does not parse vendor-specific progress. Each engine adapter owns its progress protocol and argument mapping.
- The runner does not decide the licence or install an engine. No engine source or binary is bundled in this milestone.
- The application must not enable Slice until a real adapter passes Windows integration and output validation tests.

## Engine evaluation

See [SLICING_ENGINE_EVALUATION.md](SLICING_ENGINE_EVALUATION.md). OrcaSlicer is the first external-process prototype candidate because the current CLI reference documents headless slicing actions and a named-pipe progress channel. PrusaSlicer remains an alternative with a documented automation CLI. CuraEngine remains a reference candidate with CLI and Arcus/Protobuf integration routes.

All three projects currently report AGPL-3.0. Separate-process execution is an architecture boundary, not a legal conclusion that distribution obligations disappear. Engine selection and bundling require a deliberate legal/distribution review.

## Reliability rules

1. Keep scene state independent from VTK actor instances.
2. Preserve source mesh data when editing instance transforms.
3. Do not discard the previous scene when an import fails.
4. Normalize 3MF units explicitly; never silently infer STL units.
5. Keep large file parsing and external slicing off the UI thread.
6. Never build commands through a shell string.
7. Preserve process logs and verify exit status/output before a job succeeds.
8. Test scene lifecycle, profile persistence, build-volume checks and process cancellation.
