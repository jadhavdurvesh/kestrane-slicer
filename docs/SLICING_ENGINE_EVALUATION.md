# Slicing-engine evaluation

**Review date:** 31 December 2026  
**Status:** preliminary evaluation; no engine has been selected for distribution.

## Executive decision

Use **OrcaSlicer as the first external-process prototype candidate**, not as a committed dependency. Its current CLI documentation describes headless operation, explicit slice actions, export actions and named-pipe progress reporting. This gives Kestrane a useful surface for testing an external-engine adapter without linking engine code into the application.

Keep **PrusaSlicer as the alternative candidate**. Its project README documents a CLI for automation, and its release history continues to expose a Windows executable. Its profile/configuration behavior must be checked against the exact binary version chosen for the prototype.

Keep **CuraEngine as a reference candidate**. It is designed as a reusable standalone engine, and its current project documents both CLI usage and the Arcus/Protobuf connection model used by Cura. The IPC route is worth evaluating if the generic process protocol proves insufficient.

This is not a final engine selection. A Windows proof-of-concept, representative printer/profile compatibility tests, and a legal review are required first.

## Candidate comparison

| Candidate | Current licence reported by project | Integration surface | Initial assessment |
|---|---|---|---|
| OrcaSlicer | AGPL-3.0 | Headless CLI; slice action; export actions; named-pipe progress channel | Best first prototype candidate because the documented CLI includes several integration-relevant capabilities |
| PrusaSlicer | AGPL-3.0 | CLI is documented for automation; supports FDM and mSLA workflows | Strong alternative; verify the exact target release's options and config precedence |
| CuraEngine | AGPL-3.0 | Standalone engine, CLI, and Arcus/Protobuf connection model | Technically viable, but the full Cura-style IPC path adds protocol work |

### OrcaSlicer

The official CLI mode documentation describes launching the application headlessly with model/project input files and options. Its action reference lists the `--slice` action, `--export-3mf`, `--export-slicedata`, `--export-settings` and model-inspection options. The same reference documents `--pipe` for slicing progress updates through a named pipe.

References:
- [OrcaSlicer CLI mode](https://github.com/OrcaSlicer/OrcaSlicer/wiki/cli_mode)
- [OrcaSlicer CLI actions](https://github.com/OrcaSlicer/OrcaSlicer/wiki/cli_actions)
- [OrcaSlicer import/export documentation](https://github.com/OrcaSlicer/OrcaSlicer/wiki/import_export)
- [OrcaSlicer project and licence](https://github.com/OrcaSlicer/OrcaSlicer)

For the prototype, inspect the selected release's own `--help` output and pin the release used by integration tests. Do not assume wiki options are permanently stable.

### PrusaSlicer

The official project README documents command-line use for automation and support for FDM and mSLA printers. The releases page showed **PrusaSlicer 2.9.8** as the latest release at the time of this review (10 December 2026). The prototype must query the installed binary's own help output and record the exact version used in every job.

References:
- [PrusaSlicer project README](https://github.com/prusa3d/PrusaSlicer)
- [PrusaSlicer releases](https://github.com/prusa3d/PrusaSlicer/releases)
- [PrusaSlicer licence](https://github.com/prusa3d/PrusaSlicer/blob/master/LICENSE)

The prototype must query the selected binary's `--help` output, verify how printer/filament/process configuration is loaded, and test whether an input 3MF's embedded configuration overrides or is overridden by supplied profile files. Do not build against assumptions from old CLI examples.

### CuraEngine

CuraEngine describes itself as a standalone C++ engine that can be used separately or integrated into another application. Its repository is AGPL-3.0. Cura's own backend documentation and the CuraEngine build wiki show the Arcus/Protobuf connection model (including the `connect` command) used by the Cura frontend.

References:
- [CuraEngine repository and licence](https://github.com/Ultimaker/CuraEngine)
- [CuraEngine connection/build documentation](https://github.com/Ultimaker/CuraEngine/wiki/Building-CuraEngine-From-Source)
- [Cura backend integration](https://github.com/Ultimaker/Cura/blob/main/plugins/CuraEngineBackend/CuraEngineBackend.py)

CuraEngine remains useful for comparison, particularly if a structured socket protocol is more reliable than parsing console output. Its command-line and Arcus routes should be tested separately; they are not interchangeable.

## Licence and distribution gate

All three candidates currently identify their projects as **AGPL-3.0**. Kestrane must not copy or link engine code into its own executable without a deliberate licence decision.

The initial architecture keeps the engine in a separate process and does not bundle engine binaries. That is an engineering boundary, not a legal conclusion that all distribution obligations disappear. Before shipping an engine, redistributing its binaries, or designing a networked slicing service, obtain a review of the exact integration and distribution model and fulfil the applicable source, notice and offer requirements.

No candidate source or binary is added to this repository by this milestone.

## Adapter contract

The Kestrane side should own these responsibilities:

1. Validate that every visible scene object has known physical units and fits the selected printer build volume.
2. Snapshot the scene and active printer, filament and process profiles for the job.
3. Stage model geometry and engine-specific settings in a temporary job directory.
4. Invoke the configured engine executable as a child process with a structured argument vector. Never construct a shell command string.
5. Stream stdout/stderr and engine-specific progress through adapter parsers.
6. Support cancellation, timeout policy, exit-status checks and output-file validation.
7. Preserve the job log, engine version, selected profile IDs and output metadata for diagnostics.

Engine-specific adapters should translate Kestrane's profile types into that engine's settings format. The generic process runner must not know Orca, Prusa or Cura command-line flags.

## Current implementation in this branch

- `SlicingEngineRunner` launches an executable and argument vector with Qt `QProcess`.
- Stdout and stderr are delivered as separate line events.
- Completion includes exit code, cancellation state and expected-output validation.
- Cancellation first requests termination, then kills the child if it does not exit.
- Fake-process tests cover success, non-zero exit, missing output and cancellation.
- No real slicing engine is invoked by the application. The Slice button remains disabled until an adapter has passed real-engine integration and G-code validation tests.

## Prototype acceptance tests

The first real-engine adapter must demonstrate:

- Windows x64 headless execution using a documented and pinned engine version.
- STL and 3MF inputs with consistent physical-unit handling.
- Mapping of printer, filament and process profiles.
- Correct G-code (or documented sliced-project output) creation for at least two representative printer profiles.
- Progress events and cancellation without leaving orphan processes.
- Useful diagnostics for invalid settings, unsupported profiles, failed slicing and missing output.
- G-code metadata and output checks before Kestrane marks a job successful.
- A clear installation and licence path that users can understand.
