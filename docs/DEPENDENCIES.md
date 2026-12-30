# Dependency and licence register

Dependencies are acquired through the pinned vcpkg baseline in `vcpkg.json`. Do not copy third-party source into this repository unless there is a documented reason and the licence notice is preserved.

| Dependency | Role | Current status | Licence / action |
|---|---|---|---|
| Qt 6 (`qtbase`) | Desktop widgets and OpenGL widget support | Integrated through vcpkg | Review exact Qt module licences and LGPL/GPL/commercial distribution obligations before release |
| VTK 9.3 | Rendering, Qt integration, STL import | Integrated through vcpkg | BSD-3-Clause; retain notices in source and binary distributions |
| vcpkg | Dependency management | Manifest and baseline pinned | MIT |
| lib3mf | Planned 3MF import | Not yet integrated | BSD-2-Clause; review included third-party notices when added |
| OrcaSlicer | Candidate slicing engine | Not integrated | AGPL-3.0; assess process/library integration, modification and source obligations |
| PrusaSlicer | Alternative slicing engine | Not integrated | AGPL-3.0; assess process/library integration, modification and source obligations |
| GoogleTest | Planned unit tests | Not integrated | BSD-3-Clause |

## Version policy

- The vcpkg registry baseline is pinned in `vcpkg.json`.
- Dependency upgrades happen in dedicated changes and must pass a clean Windows build.
- Record the exact resolved package versions in release notes.
- Keep third-party notices and licence texts with distributed binaries.

## Important distribution note

“Open source” does not mean every licence has the same obligations. BSD-style dependencies are generally straightforward to redistribute with notices. Qt and any future AGPL slicing-engine integration need a deliberate compliance review before Kestrane binaries are distributed. This register is engineering guidance, not legal advice.
