# The workshop

Where a cabinet is mixed from its responses and an amplifier is opened, changed and baked. Phases 13 and 14 of
[the redesign](README.md). What the pages work on is in [the cabinets](../SUSHIDSP/CABINETS.md) and [the gear
packages](../SUSHIDSP/GEAR_PACKAGES.md).

## The cabinet page

A cabinet has two faces, and a switch over the view turns between them: **Room**, the studio as it is, and
**Responses**.

```
+--------------------------------------------------------------+
| Room | Responses  [+ Add a response][Align][Export WAV][Bake] |
+--------------------------------------------------------------+
| the response of the sum, bold, and of each response, thin    |
| 20 Hz                                                 20 kHz |
+--------------------------------------------------------------+
| 1 name         M S o   level delay start length  low  high   |
| 2 name         M S o   level delay start length  low  high   |
+--------------------------------------------------------------+
| the whole:                       low cut  high cut  level    |
+--------------------------------------------------------------+
```

- Every control is a knob of the kind the amplifiers have, and is heard while it turns.
- **Align** brings the other responses into step with the first. **Export WAV** writes the rendered response for
  any other program that takes one. **Bake** puts the cabinet with its sounds onto the shelf.
- A row whose file is missing says so, and a click on it looks for the file.

## The inside of a piece of gear

The large view of an amplifier or a pedal has a second face, **Inside**. A blank one has it too.

```
+--------------------------------------------------------------+
| Front | Inside         [Stock] [Mine] [All stock] [Bake]     |
+----------------------------------------+---------------------+
| V1A                                    | Your code           |
|  (o) Plate resistor    (o) Bypass      |  Whole preamp       |
|      100 k                 22 uF       |  the stock circuit  |
| Tone stack                             |            [Load..] |
|  (o) Slope resistor    (o) Treble cap  |  Power amp          |
|      47 k                  470 p       |  the stock circuit  |
+----------------------------------------+---------------------+
```

- The parts stand by the stage they belong to, from the input to the output, as a schematic is read. A value
  is a knob over its range; a tube or a diode is a choice.
- A part that differs from the drawing is in the accent color, and a double click puts it back.
- A socket names the code in it. **Load** takes the file `sd gear build` made, and **Again** reads it once more
  after a change.
- **Stock** and **Mine** play one or the other, to compare. **All stock** takes every change out.
- Code that broke off while playing, or that this build cannot run, is said under the heading.

A change is an edit of the rig. It is undone like one and saved in the preset, with or without a package. A knob
that is held is one edit.

## Baking

**Bake** asks for what the gear cannot say by itself: its name, the author, the licence and a sentence about it.
Then it plays the gear, shows the loudness and the time a block took, or why the gear did not pass, and writes the
package onto the shelf.

## The shelf

Packages stand in the selector's tabs in front of the shipped gear, with their author and the product they were
made from under the name. A double click places one, and it is a slot like any other. The cross deletes the file, on
the second click. A `.sushidsp` file dropped on the window lands on the shelf. The shelf is the folder `addons`
beside the presets.

## Units

| Unit | Does |
| --- | --- |
| `CabinetDesk` | The interface the responses page works through: reads and writes one cabinet's recipe |
| `GearDesk` | The same for the inside of one slot's gear |
| `PackageShelf` | Lists, reads, adds and removes the packages of a folder |
| `CabinetPage`, `WorkbenchPage`, `BakeWindow`, `PackageList` | The pages, each on one of these |

Each interface has an in-memory implementation or runs over in-memory files, so the pages are tested without
files or sound.
