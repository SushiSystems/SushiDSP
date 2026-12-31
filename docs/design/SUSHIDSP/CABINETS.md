# Cabinets

A cabinet made of several responses with settings of their own, that a person can change, save and hand to
someone else. Phase 19 of [the SushiDSP design](README.md); its page in the window is in [the
workshop](../GUI_UX_REDESIGN/WORKSHOP.md).

## Problem

A cabinet is one WAV file. Its channels are averaged, it is cut at 200 ms and levelled, and nothing about it
can be set.

- One response is one microphone at one place. A recorded sound is usually two of them, mixed.
- A preset names the file by its full path. On another machine the file is not there, and the slot forgets
  it.
- A new response replaces the old one between two blocks with an empty history, so the sound breaks off. A
  knob that changes the response cannot be turned while playing.

## Solution

### A cabinet is a recipe

`CabinetDesign` is plain data, in `modules/nodes/cabinet`:

| Part | Holds |
| --- | --- |
| The cabinet | Name, author, licence, notes |
| Up to eight responses | Each its file, its sound's hash, name, level, polarity, delay, start, length, fade, low cut, high cut, mute and solo |
| The whole | Low cut, high cut and level |

### Eight responses cost what one costs

Every setting in the recipe is linear and does not change with time. The sum of filtered, delayed and scaled
responses is therefore itself one response. `render_cabinet()` computes it on the control thread and the
node convolves once, as it does today. Running each response live would cost one convolution per microphone
and sound the same.

- Each response is levelled when it is read, as today. The sum is not levelled again, since a level knob
  would then undo itself.
- A delay is set in milliseconds and shown in centimetres too, and moves by fractions of a sample.
- **Align** finds the delay and the polarity at which a response agrees best with the first one, by their
  cross-correlation, and writes both into the recipe. It is a button and never runs unasked: two microphones
  out of step are a sound some want.

### Turning a knob while playing

`PartitionedConvolution` keeps the spectra of the past input and the spectra of the response apart. The past
input does not depend on the response, so a new response can use it at once. The node keeps one history,
long enough for 200 ms, and publishes only the response's spectra through the `RtSwapSlot` it has. In the
block that takes them, it sums both sets over the same history and fades across one partition, 128 samples
at 48 kHz. That block costs one more sum and one more inverse transform; every other block costs what it
does now. The history has a fixed length, so the audio thread allocates nothing.

### What a preset holds

A preset from format 5 on writes a cabinet node's recipe under `"cabinet"`. A preset of format 4 has a
`"cabinet_ir"`, which is read as a recipe with that one response and every setting at rest; it sounds the
same.

A response is named by its place in the library when it stands there, by its path otherwise, and by the hash
of its samples in both cases. A file that is not found is looked for by its hash in the library. When it is
not there either, the cabinet keeps its recipe, says which file is missing and offers to look for it. It
plays the responses it has. A path to another computer is not opened until a person chooses a file there, because
opening one signs in to that computer; the response is looked for by its hash instead.

### Out and in

- A cabinet is baked into a [package](GEAR_PACKAGES.md), with its responses inside.
- It is exported as one WAV as well: the rendered response, for any other program that takes one.
- A WAV dropped on a cabinet's responses adds one. A package dropped on the window goes to the shelf.

## Alternatives set aside

- A stereo cabinet, each response with a pan of its own. It doubles the convolution and widens a node every
  rig holds. A rig already has two cabinets, each with a pan on its strip.

## What it does not do

A recorded response changes the tone. It changes neither the box the room hears nor the load the amplifier
drives: a power stage keeps the speaker impedance its drawing was solved with. A cabinet with a box of its own
is in [the computed cabinets](COMPUTED_CABINETS.md).

## Tests

| Promise | Oracle |
| --- | --- |
| One response at rest renders to the file as the loader conditions it today | The loader's own output, sample for sample |
| Two responses render to their sum | Direct convolution of each, added |
| A delay of a whole number of samples shifts, and of half a sample keeps the magnitude | Closed form |
| Align finds a shift and an inversion that were put in | The values put in |
| A swap to the same response changes no sample | The run without a swap |
| A swap leaves no step larger than the signal's own | The largest difference between neighbouring samples on either side |
| The block that swaps allocates nothing | The allocation trap |
