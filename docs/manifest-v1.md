# Patch Manifest V1

This document defines a practical first version of a portable preset/state
format for `patch->preset->future.`.

The goal is not to publish a universal standard on day one. The goal is to
define a stable internal format that can later be opened up for hardware
profiles, plugins, and third-party editor definitions.

## Goals

- Store more than one preset in a single file.
- Support hardware synths, plugins, and virtual instruments.
- Stay human-readable where possible.
- Allow opaque vendor/plugin state blobs when parameters are not portable.
- Version the file format from the start.
- Separate:
  - bundle data
  - instrument definitions
  - transport/import/export logic

## Non-goals for V1

- A perfect cross-plugin interchange standard.
- Lossless normalized parameter interchange between unrelated synths.
- Replacing native plugin preset formats.
- Solving plugin discovery/hosting in the manifest itself.

## Core Model

V1 has three layers.

1. `Manifest`
   A portable file containing one or more patch entries.

2. `Instrument Definition`
   A declarative description of parameters, ranges, labels, display formatting,
   UI grouping, and import/export capabilities.

3. `Adapter`
   Runtime code that knows how to capture/restore a device or plugin state.

## File Types

### 1. Manifest file

Suggested extension:

- `.pbundle.json`

Suggested top-level schema ID:

- `patch-present/manifest-v1`

### 2. Instrument definition file

Suggested extension:

- `.pdef.json`

Suggested top-level schema ID:

- `patch-present/instrument-definition-v1`

## Manifest Structure

```json
{
  "schema": "patch-present/manifest-v1",
  "manifestVersion": 1,
  "name": "my studio set",
  "createdAt": "2026-03-09T18:30:00Z",
  "updatedAt": "2026-03-09T18:30:00Z",
  "author": "Josh",
  "entries": []
}
```

### Entry model

Each entry represents one restorable sound source state.

```json
{
  "id": "uuid-or-stable-id",
  "device": {},
  "preset": {},
  "metadata": {}
}
```

### Device block

```json
{
  "type": "hardware",
  "definitionId": "roland.jx3p.kiwi3p",
  "displayName": "Roland JX-3P",
  "manufacturer": "Roland / Kiwitechnics",
  "pluginFormat": null,
  "pluginId": null,
  "pluginVersion": null
}
```

For plugins:

```json
{
  "type": "plugin",
  "definitionId": "com.u-he.diva",
  "displayName": "Diva",
  "manufacturer": "u-he",
  "pluginFormat": "vst3",
  "pluginId": "com.u-he.diva",
  "pluginVersion": "1.4.6"
}
```

### Preset block

V1 supports two state forms:

- `parameterState`
  Portable, searchable, diff-friendly.

- `opaqueState`
  Exact vendor/plugin blob when parameters are incomplete or unstable.

Either block can exist alone, or both can exist together.

```json
{
  "name": "glass choir",
  "folder": "pads",
  "parameterState": {
    "encoding": "param-map-v1",
    "values": {
      "8": 12,
      "27": 80
    },
    "midiMappings": {
      "27": 74
    },
    "macros": {}
  },
  "opaqueState": null
}
```

Plugin example:

```json
{
  "name": "warm pad",
  "folder": "vst favorites",
  "parameterState": {
    "encoding": "param-map-v1",
    "values": {
      "cutoff": 0.62,
      "envAmount": 0.41
    }
  },
  "opaqueState": {
    "encoding": "juce-memoryblock-base64",
    "data": "AAECAwQFBg..."
  }
}
```

### Metadata block

```json
{
  "tags": ["pad", "chorus", "live-set-a"],
  "notes": "Used in intro section",
  "source": "edited-from-factory",
  "favorite": true
}
```

## Instrument Definition Structure

An instrument definition is the reusable description of a synth or plugin
surface.

```json
{
  "schema": "patch-present/instrument-definition-v1",
  "definitionVersion": 1,
  "id": "roland.jx3p.kiwi3p",
  "displayName": "Roland JX-3P (Kiwi-3P Matrix)",
  "manufacturer": "Roland / Kiwitechnics",
  "kind": "hardware",
  "capabilities": {
    "parameterImport": true,
    "parameterExport": true,
    "opaqueStateImport": false,
    "opaqueStateExport": false,
    "midiLearn": true
  },
  "ui": {
    "pages": [],
    "sections": []
  },
  "parameters": []
}
```

### Parameter definition

```json
{
  "id": "27",
  "name": "Cutoff",
  "section": "VCF",
  "type": "continuous",
  "storageType": "int",
  "min": 0,
  "max": 127,
  "default": 80,
  "labels": [],
  "display": {
    "kind": "approx-frequency-hz"
  }
}
```

Discrete parameter example:

```json
{
  "id": "77",
  "name": "Osc Mode",
  "section": "OP 1",
  "type": "discrete",
  "storageType": "int",
  "min": 0,
  "max": 1,
  "default": 0,
  "labels": ["Ratio", "Fixed"],
  "display": {
    "kind": "label"
  }
}
```

## Adapter Contract

The app runtime needs an adapter interface that sits above either hardware or
plugin transport.

Suggested responsibilities:

- `captureState()`
  Pull current state from device/plugin.

- `applyState()`
  Push stored state to device/plugin.

- `supportsParameterState()`
  Whether the adapter can round-trip parameters individually.

- `supportsOpaqueState()`
  Whether the adapter can round-trip an exact vendor/plugin state blob.

- `getIdentity()`
  Stable identity fields for matching a manifest entry to a live target.

- `getDefinitionId()`
  Links runtime behavior to the static definition file.

## Recommended Runtime Types

### Manifest

- `ManifestBundle`
- `ManifestEntry`
- `DeviceIdentity`
- `PresetState`
- `OpaqueStateBlob`
- `EntryMetadata`

### Definition

- `InstrumentDefinition`
- `ParameterDefinition`
- `PageDefinition`
- `SectionDefinition`
- `DisplayRule`

### Adapter

- `InstrumentAdapter`
- `HardwareAdapter`
- `PluginAdapter`

## State Strategy by Device Type

### Hardware

Preferred order:

1. parameter map
2. optional raw dump blob

Why:

- parameter maps are diffable and portable
- hardware protocols are usually already parameter-oriented

### Plugins

Preferred order:

1. opaque plugin state chunk
2. optional parameter map snapshot for search/display

Why:

- exact plugin restoration often depends on vendor-specific chunks
- plugin parameter IDs and semantics can drift across versions

## Current App Mapping

The current app already has the pieces for an initial migration:

- `Preset`
  maps cleanly to `entry.preset.parameterState`

- `PresetManager`
  already serializes JSON

- `SynthProfile`
  is effectively a runtime instrument definition

- `ParameterDef`
  already contains:
  - id
  - name
  - section
  - min/max/default
  - labels
  - display formatter

That means V1 can be introduced without rewriting the whole editor.

## Migration Path

### Phase 1

- Keep current per-preset JSON for compatibility.
- Add manifest bundle save/load.
- Map current synth profiles into a serialized definition shape.

### Phase 2

- Introduce definition-file loading from disk.
- Allow third parties to ship `.pdef.json` files.
- Decouple UI layout from compiled-in synth profiles.

### Phase 3

- Add plugin adapters.
- Support opaque plugin state chunks.
- Add plugin-host discovery and restore workflows.

## Compatibility Rules

- `schema` is mandatory.
- `manifestVersion` and `definitionVersion` are mandatory.
- Unknown fields must be ignored.
- Existing fields must not change meaning inside a version line.
- New optional fields are allowed in minor revisions.

## Open Questions

- How should plugin identity be normalized across AU/VST3?
- Do we want a single bundle file or directory-based bundle package?
- Should large opaque plugin blobs be embedded inline or stored as sidecar
  files?
- Should controller mappings live at the entry level only, or also support
  global/template mappings?

## Recommendation

Build V1 as:

- JSON manifest bundle
- JSON instrument definition
- hardware-first adapters
- plugin opaque-state support later

That is enough to turn `patch->preset->future.` from a synth editor into a portable state
library without overcommitting to a public standard too early.
