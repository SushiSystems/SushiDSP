# `modules/session/gear_package`

Changed gear and mixed cabinets as data, as JSON in a preset, and as `.sushidsp` files that people hand on.

## Owns

| Header | Holds |
| --- | --- |
| `gear_design.hpp` | `GearDesign`: a product, its changed parts, its code and where its knobs start |
| `gear_codec.hpp` | A design to JSON and back |
| `cabinet_codec.hpp` | A `CabinetDesign` to JSON and back |
| `package_file.hpp` | `GearPackage`, one design or one cabinet with its sounds, to a file's bytes and back |
| `program_loader.hpp` | `ProgramLoader`, the port behind which a design's code is made to run, and a cache over one |
| `bake_check.hpp` | `check_gear()`, the test gear passes before it is baked |

Presets write a slot's gear and cabinet through the two codecs, so a package and a preset hold the same
objects.

## Depends on

[`cabinet`](../../nodes/cabinet/README.md) for the cabinet's recipe, `core` and `io`, and `nlohmann_json` for
the JSON itself, privately. It names no product: `check_gear()` takes a `NodeDescriptor`.

## The file

A `.sushidsp` file is one JSON object. This is version 2.

| Key | Holds |
| --- | --- |
| `format_version` | 2 |
| `kind` | `"gear"` or `"cabinet"` |
| `gear` | For `"gear"`: the object below |
| `cabinet` | For `"cabinet"`: the recipe, as `cabinet_codec.hpp` writes it, below |
| `sounds` | For `"cabinet"`: an object from the hash of each file the recipe plays to its sound |

The `gear` object. A key whose value is empty is left out.

| Key | Holds |
| --- | --- |
| `name`, `author`, `licence`, `notes` | Texts |
| `base` | The id of the product it was made from, which a package must have |
| `parts` | An object from a part's id to its value over the drawing's, or to the place of a choice |
| `programs` | An object from a socket's id to `{"name", "module"}`, the module in Base64, at most 8 MiB |
| `knobs` | An object from a parameter's id to where it starts |

What a computed cabinet adds to a recipe. A recording's response has none of it.

| Key | Holds |
| --- | --- |
| `build` | `layout`, one of `1x12`, `2x12`, `2x12_upright`, `4x12`, `1x10`, `2x10` and `4x10`; the measures of the box in metres, with `spacing_m` from the middle of one speaker to the next; and `speakers`, one `{"model", "file", "hash"}` per place |
| `finish` | The key of the covering; without it the cabinet looks like its amplifier. A host draws one it does not know the same way |
| A response's `microphone` | `speaker`, `offset_mm`, `distance_mm`, `angle_deg`, `behind` and `capsule`: `pressure`, `cardioid` or `gradient`. `offset_mm` runs from -200 to 200. A response with it and no `file` is computed |

A sound is `{"sample_rate", "samples"}`: a rate from 8 to 384 kHz, and Base64 over mono 32-bit
little-endian floats. A sound whose samples do not match the hash it stands under is refused.

| Version | What a reader does |
| --- | --- |
| 2 | Reads and writes it, the current one |
| 1 | Reads it; it has no `build` and no `microphone` |
| Later | Refuses it with `PackageStatus::NewerFormat` and changes nothing |

## A file from a stranger

`package_from_bytes()` runs nothing. A file over 64 MiB, one that is not an object of a known version and
kind, and one that lacks its base product or a sound is refused with a status, and the package handed in stays
as it was. A part that is not a number is left out. A part outside its range is held at the end when the node
is built, since only the product knows the range.

Code reaches the processor only through a `ProgramLoader`, whose programs have no way out of their own memory;
[`gear_runtime`](../gear_runtime/README.md) says how. A refused program leaves its socket stock, and
`modification_of()` says which one and why.

## The bake check

`check_gear()` plays a plucked string through the gear at 44.1, 48 and 96 kHz, with its knobs where they
start, all at the bottom and all at the top. The gear fails when its circuit cannot be solved, a sample is not
finite, a program breaks off, nothing is heard where the knobs start, or a block takes longer to compute than
to play. The report carries the loudness and the time a block took.

## Designs

<!-- designs:begin -->
<!-- designs:end -->
