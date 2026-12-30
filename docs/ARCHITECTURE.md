# Architecture decision record — initial direction

## Product boundary

Kestrane Slicer owns the desktop experience, project workflow, profile UX, preview UX and application orchestration. A replaceable slicing-engine adapter owns communication with the selected slicing implementation.

## Proposed dependency boundaries

```text
Desktop UI (Qt)
    |
Application services / job orchestration
    |------------------|
Project & profiles   Slicing adapter
                         |
                 Engine implementation
                         |
             Toolpaths / G-code / reports
```

## Decisions still required

- Select and pin the slicer engine after CLI/API and licence review.
- Decide whether the first integration is a subprocess or in-process library.
- Select a 3D viewport implementation and validate Windows GPU-driver compatibility.
- Define printer-profile compatibility and migration rules.
- Define supported G-code dialects and output-validation requirements.

## Why the adapter matters

The UI must not depend on engine-specific classes or data structures. Convert engine output into Kestrane-owned data transfer objects (layers, paths, warnings and estimates) at the adapter boundary. This keeps coupling low and makes engine replacement testable.
