# `assets/fonts`, the interface's typeface

The host sets all its text in Barlow, a grotesque with a condensed cut for names and captions. `applications/host_gui/CMakeLists.txt` copies this folder beside the executable, and
`applications/host_gui/ui/fonts.cpp` loads it from there. With the folder missing, the host falls
back to Dear ImGui's built-in font and says so in the log.

| File | Used for | SHA-256 |
| --- | --- | --- |
| `Barlow-Regular.ttf` | Running text and values | `95aa02c7c43096e0dd44d787ba6216864a67157e402adab59b35572e0c1577ea` |
| `Barlow-SemiBold.ttf` | Values that have to stand out | `86577cb32f8abe3673db53ca0f4221e6856751a4f6730c867e00f720f8bb1fc5` |
| `BarlowCondensed-SemiBold.ttf` | Names, captions and headings | `7b619d14bc2327509a9ef32b0890f709626f7ecc9ff61191c2a4314c5499d2d9` |

- **Source:** the `ofl/barlow` and `ofl/barlowcondensed` folders of
  <https://github.com/google/fonts>, which take the family from <https://github.com/jpt/barlow>.
- **Licence:** SIL Open Font License 1.1, Copyright 2017 The Barlow Project Authors. The text is
  in `OFL.txt` and ships beside the fonts. The files are unmodified.
