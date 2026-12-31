# The workshop

Where a cabinet is mixed from its responses and an amplifier is opened, changed and baked. Phases 13 to 16 of
[the redesign](README.md). What the pages work on is in [the cabinets](../SUSHIDSP/CABINETS.md) and [the gear
packages](../SUSHIDSP/GEAR_PACKAGES.md).

## The cabinet page

A cabinet has three faces, and a switch over the view turns between them: **Cabinet**, where it is built and
which opens first, **Responses**, and **Room**, the studio as it is.

```
+--------------------------------------------------------------+
| Cabinet | Responses | Room [+ Microphone][+ Add..]...   |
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
- The rows are put in another order by dragging one by its name, or with the two arrows at its right end.
- A row whose file is missing says so, and a click on it looks for the file.
- A computed response says where it is heard in place of a file's name. Its menu holds the microphone's place,
  side and capsule, and **Play a file instead**; the menu of a response that plays a file in a computed one's
  place holds the way back. **+ Microphone** adds one and is there when the cabinet has a box.

## The cabinet

Phases 16 to 18. What the knobs work on is in [the computed cabinets](../SUSHIDSP/COMPUTED_CABINETS.md).

```
+--------------------------------------------------------------+
| Cabinet | Responses | Room                                   |
| [Speakers: 4x12...]                        [][][][][][][][]  |
|                      ____________                            |
|                     /           /|                           |
|                    +-----------+ |                           |
|                    | (o)   (o) | |                           |
|                    | (o)   (o) | /                           |
| [Front][Back][Cloth]-----------+/                            |
+--------------------------------------------------------------+
| Width  Height  Depth  Distance  Open back  Wadding  Power    |
+--------------------------------------------------------------+
```

- The cabinet stands in 3D. A drag turns it, the wheel comes closer, and **Front** and **Back** turn it round. An open
  back shows the magnets. Each computed microphone stands where it is heard from.
- One button names the layout and opens the list of all of them.
- **Cloth** covers the speakers. It is off at first, so that they can be seen and exchanged.
- The swatches at the right choose the covering: that of the amplifier, or one of ten. A covering is no sound.
- **Speaker distance** is not there for a single speaker, and ends where the box does.
- A click on a speaker opens the list of models that fit the place, and **Impulse response** for a file. A
  speaker whose file is gone says so and plays its model.
- A knob is heard when it is let go, since solving a box takes longer than a frame.
- A cabinet of recordings alone has no box until a layout is chosen. Its recordings stay as they are.
- A cabinet that is added is computed. The list of cabinets holds the plain boxes and, under **Amplifier cabinets**,
  the ones the amplifiers belong to. The plain 4x12 plays the bundled recording in its computed response's place when
  that file is there.
- An amplifier that is placed or changed brings its own cabinet to a path without one. Where another cabinet stands,
  the window asks which of the two to hear; closing the question keeps the old one. A blank amplifier has no cabinet
  of its own and asks nothing.
- The chain and the lists show a cabinet flat from the front, as they show amplifiers and microphones, in its own
  measures and covering. The 3D view belongs to this page and to the room.
- A computed microphone's distance and its way off the middle go under zero: behind the cabinet, and to the other
  side of the speaker.

## Capturing a cabinet

Phase 15. **Capture** stands beside **Add a response** and opens a window over the page. How the response is
computed is in [the deconvolver](../SUSHIDSP/DECONVOLVER.md).

```
+--------------------------------------------------------------+
| 1. [15 s] [48 kHz] [Save the tone...] [Use another tone...]  |
|    Tone: test tone.wav                                       |
| 2. sm57.wav   Drift 21.0 ppm, 71.0 dB over the noise         |
|    r121.wav   ..., clipped: lower the input                  |
|    [Add a recording...]                                      |
| 3. (o) Ready to use   ( ) Raw                                |
+--------------------------------------------------------------+
|                    [Write WAV]   [Add to this cabinet]       |
+--------------------------------------------------------------+
```

- The length of the tone is typed or dragged, from 1 to 120 seconds, and starts at 15.
- **From files** comes first: the tone is saved, played and recorded anywhere, and the recordings are dropped on
  the window. Each row says what was found in its recording.
- **Play and record**, a second way beside the files that is not built yet, plays the tone through a chosen output and records the chosen inputs. It opens with the
  tone's level at its lowest, and a click on **Stop** ends the tone at once: a sweep is loud and goes through a
  person's own speaker.
- **Ready to use** is chosen at the start. **Write WAV** writes one file for each recording, **Add to this
  cabinet** writes them and adds each as a response. A raw one is for other programs and is not added.
- The computing runs off the window's thread, and the window shows that it works.

## The inside of a piece of gear

The large view of an amplifier or a pedal has a second face, **Inside**. A blank one has it too; the selector
does not offer the blank ones, which come with a package or a preset.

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
- A part that differs from the drawing is in the accent color. A double click on its knob puts it back, and one
  on its number types an exact value.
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
