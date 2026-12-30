# Dependency and licence register

Dependencies are acquired through the pinned vcpkg baseline in `vcpkg.json`. Do not copy third-party source into this repository unless there is a documented reason and the licence notice is preserved.

| Dependency | Version / role | Current status | Licence / action |
|---|---|---|---|
| Qt 6 (`qtbase`) | Desktop widgets and OpenGL widget support | Integrated through vcpkg | Review exact Qt module licences and LGPL/GPL/commercial distribution obligations before release |
| VTK 9.3 | Rendering, Qt integration and STL import | Integrated through vcpkg | BSD-3-Clause; retain notices in source and binary distributions |
| lib3mf 2.5.0 | 3MF package reading, build items, component transforms and units | Integrated through vcpkg | BSD-2-Clause; retain copyright and disclaimer notices |
| vcpkg | Dependency management | Manifest and baseline pinned | MIT |
| OrcaSlicer | Candidate slicing engine | Not integrated | AGPL-3.0; assess process/library integration, modification and source obligations |
| PrusaSlicer | Alternative slicing engine | Not integrated | AGPL-3.0; assess process/library integration, modification and source obligations |
| GoogleTest | Planned unit tests | Not integrated | BSD-3-Clause |

## Version policy

- The vcpkg registry baseline is pinned in `vcpkg.json`.
- Dependency upgrades happen in dedicated changes and must pass the Windows GitHub Actions build.
- Record exact resolved package versions in release notes.
- Keep third-party notices and licence texts with distributed binaries.

## Important distribution note

“Open source” does not mean every licence has the same obligations. BSD-style dependencies are generally straightforward to redistribute with notices. Qt and any future AGPL slicing-engine integration need a deliberate compliance review before Kestrane binaries are distributed. This register is engineering guidance, not legal advice.
