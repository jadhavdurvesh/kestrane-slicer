# Dependency and licence register

This file is a living inventory. Do not add third-party code or binaries until the exact version, source URL, licence and distribution obligations have been reviewed.

| Dependency | Intended role | Status | Licence review |
|---|---|---|---|
| Qt 6 | Desktop UI | Planned / build dependency | Confirm selected Qt modules and LGPL/GPL/commercial obligations |
| OrcaSlicer | Candidate slicing engine | Not integrated | AGPL-3.0; assess process/library integration and source obligations |
| PrusaSlicer | Alternative slicing engine | Not integrated | AGPL-3.0; assess process/library integration and source obligations |
| Assimp | Potential model import | Not integrated | Verify version and licence |
| lib3mf | Potential 3MF support | Not integrated | Verify version and licence |
| CGAL | Potential geometry algorithms | Not integrated | Verify package edition and applicable licence |
| GoogleTest | Automated tests | Not integrated | BSD-3-Clause |

## Policy

- Pin exact releases or commit hashes.
- Keep notices and licence texts with distributed dependencies.
- Record modifications to third-party components.
- Re-evaluate obligations before publishing binaries or source releases.
