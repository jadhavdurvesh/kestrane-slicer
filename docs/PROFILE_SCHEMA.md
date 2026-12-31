# Profile library schema

Kestrane stores one user-owned JSON document under Qt's `QStandardPaths::AppConfigLocation`:

```text
profiles/profile-library.json
```

The root contains `schemaVersion: 1`, arrays named `printers`, `filaments` and `processes`, plus a `selected` object containing the active profile IDs.

## Printer profile

- `id`, `name`, `manufacturer`
- `bedWidthMm`, `bedDepthMm`, `maxHeightMm`
- `nozzleDiameterMm`

The current validator assumes a centered rectangular bed.

## Filament profile

- `id`, `name`, `material`
- `diameterMm`
- `nozzleTemperatureC`, `bedTemperatureC`
- `coolingFanPercent`

Built-in temperature and fan values are generic starting points only. Check the actual spool and printer manufacturer's recommendations before printing.

## Process profile

- `id`, `name`
- `layerHeightMm`, `firstLayerHeightMm`
- `wallCount`, `infillPercent`
- `printSpeedMmPerSecond`

These values are stored and displayed by the application; they are not passed to a slicing engine yet.

## Persistence and validation

Kestrane validates profile IDs, required names, dimensions, temperatures, fan percentage, layer heights, wall count, infill and speed ranges. Invalid JSON, duplicate IDs, empty profile sets or unsupported schema versions are rejected.

Writes use `QSaveFile` to replace the profile document atomically. The built-in profile set remains available in memory when an existing document cannot be loaded.

The application provides `+`, **Edit** and **Delete** controls for custom printer, filament and process profiles. The last profile in each category cannot be deleted. Profile edits and removals are rolled back in memory when an atomic save fails. Back up the JSON document before manual edits.
