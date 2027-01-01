# Look

What the host looks like and why. The palette is `applications/host_gui/ui/theme.cpp`, the
typeface `ui/fonts.cpp`, the gear `ui/gear_art.cpp` and `ui/panel_library.cpp`, the controls
`ui/widgets.cpp`.

## Two themes

SushiDSP uses the Sushi Systems slate brand palette (`Dark` and `Light`) with the `#f0a500`
brand accent; the canonical surface, text, border and accent values live in SushiWeb's
`packages/brand/palette.json`.

| Theme | Taken from | Ground | Ink | Accent | Second accent |
| --- | --- | --- | --- | --- | --- |
| Dark | Slate dark surfaces with `#f0a500` | `13 16 21` | `234 238 243` | `240 165 0` | `232 192 104` |
| Light | Slate light surfaces with `#f0a500` | `246 248 250` | `18 24 31` | `240 165 0` | `196 132 29` |

The accent marks one thing at a time: what is selected, or what is recording. Gold marks a value
that was set. `notice` in the light look uses `140 82 0` so attention text stays above 4.5:1 on
both bars and panes. A color is never the only sign of a state; a selected tab also changes its
face and a muted strip its caption.

Earlier settings files that saved `"look": "Hinoki"` open in `Light`.

Both palettes fill the same `Palette` struct, so a view names a role (`ink`, `panel`, `well`) and
never a color. A button of the top bar switches the theme while the host runs, and the host keeps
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

The drawings copy no maker's trade dress. One rule separates material colour from theme
lighting across the host:

1. **Model and data units** (free of ImGui and `theme.hpp`: `amplifier_panels.cpp`,
   `effect_panels.cpp`, `blank_panels.cpp`, `panel_library.cpp`, `cabinet_finish.cpp`,
   `cabinet_model.cpp`, `furniture_model.cpp`, `surface_layout.cpp`) store material albedos
   under neutral white light with no theme cast baked in. Neutral materials use achromatic RGB;
   physical hues (wood, brass, tweed, oxblood, painted pedals, glass, skin) keep their real colour.
2. **Lighting and contrast** (`applications/host_gui/ui/gear_lighting.hpp`, free of ImGui) is the
   single home for WCAG relative luminance, contrast ratio, `contrast_ink`, `ThemeLight`
   (`light_from_theme`), `tint_albedo` and `shade_albedo`.
3. **Draw units** (`gear_bodies.cpp`, `gear_art.cpp`, `widgets.cpp`, `panel_switches.cpp`,
   `gear_view.cpp`, `microphone_picture.cpp`, `shell_painter.cpp`, `scene_painter.cpp`) apply
   `theme_light()` to every albedo, rod, decal, highlight and shadow at draw time.
4. **UI chrome and overlays** (`theme.cpp`, `studio_painter.cpp`, `studio_view.cpp`,
   `cabinet_stage.cpp`, `chain_view.cpp`) read `Palette` roles and pick filled-control text
   with `contrast_ink`.

The plates are SushiDSP's, and the names on them are the light changes the owner chose.

What a panel does copy is where its controls stand and what kind they are, so that a hand that knows
the amplifier finds them. An amplifier's front follows the drawing in its owner's manual: a lever is
a lever with its positions the same way up, a push-pull knob has its collar, and two input jacks are
two jacks. Three rules hold on every head:

- A control that does nothing in the model is not drawn. The place of a reverb knob stays empty.
- What the amplifier has on its rear panel stands on its rear, which a button at its left turns to the front.
- The host's own input trim and output level stand at the two ends of the rear, in one place on
  every head, and leave the front to the amplifier.

## Controls

A knob turns with a vertical drag, finer with Shift, and returns to its default on a double click.
The wheel turns it too. While the pointer is on it, a tip shows its name and its value with the unit.
A fader answers the same way.

Every number on screen can be typed. A double click on the number, or the right button on its knob, fader or
slider, opens a field that takes an exact value with or without its unit. The two double clicks do not collide:
the control goes to its default and the number is typed.

A selector is dragged like every other knob and clicks from one choice to the next on the way. It
stops at its first and last choice, and a wheel notch moves it one choice. A click alone does
nothing, so a missed choice is never a whole turn away.

A lever of two positions goes over on a click; one of three goes to the position pressed, or follows
a drag. A button, a jack or a channel's lamp puts its switch on the step it stands for.
