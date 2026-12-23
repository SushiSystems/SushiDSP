# Look

What the host looks like and why. The palette is `applications/host_gui/ui/theme.cpp`, the
typeface `ui/fonts.cpp`, the gear `ui/gear_art.cpp` and `ui/panel_library.cpp`, the controls
`ui/widgets.cpp`.

## Two themes

SushiDSP is named after a table, so the two looks are the two surfaces of one.

| Theme | Taken from | Ground | Ink | Accent | Second accent |
| --- | --- | --- | --- | --- | --- |
| Urushi | Black lacquer with vermilion and gold | `18 13 12` | `243 234 219` | `226 73 47` | `230 180 90` |
| Hinoki | Pale cypress, ink and vermilion | `233 220 195` | `42 29 18` | `192 52 29` | `176 114 15` |

The accent marks one thing at a time: what is selected, or what is recording. Gold marks a value
that was set. A color is never the only sign of a state; a selected tab also changes its face and
a muted strip its caption.

Both palettes fill the same `Palette` struct, so a view names a role (`ink`, `panel`, `well`) and
never a color. The settings window switches the theme while the host runs, and the host keeps
the choice with the audio device in its settings file.

## Typeface

Barlow, from `assets/fonts`, under the SIL Open Font License. The condensed cut sets every caption
under a knob and above a fader, where the width of the longest name decides the spacing. The fonts
are baked again when the window's scale changes, so text stays sharp at every size.

## Alignment

Every view draws in design units on a `Canvas`, which maps a fixed design size onto the pixels the
window gives. A position is written once, in units, and nothing reads the cursor of the previous
item. Two rules follow:

- A caption is centred on the control it names, and controls of one row share one centre line.
- A panel's controls are placed on a grid the product declares. `ui/test_panel_library.cpp` checks
  that no two controls of a product overlap and that all stand inside the panel.

An ImGui field, where a person types, is fitted into the same units by `FieldFrame`.

## Gear

Each product is drawn as vector shapes: the head or the pedal, its cloth, its plate, its knobs and
its lamp. The same drawing serves the thumbnail in the gear selector, the small picture in the
chain and the large view, so what is chosen is what is worked. A product with no panel of its own
gets one laid out from its parameters, in the plate of its kind.

The drawings copy no maker's trade dress. The plates are SushiDSP's, in the two themes' materials,
and the names on them are the light changes the owner chose.

## Controls

A knob turns with a vertical drag, finer with Shift, and returns to its default on a double click.
The wheel turns it too. While the pointer is on it, a tip shows its name and its value with the unit.
Faders and switches answer the same way, and a selector moves one choice per click or wheel notch.
