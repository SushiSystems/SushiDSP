# Make your own gear

**Describes:** `applications/host_gui/ui/workbench_page.cpp`, `cli/sushidsp/services/gear.py`

How to change an amplifier or a pedal, put code of your own into it, and hand it to other people as one file. Start the editor with `sd host`.

## Change a part

1. Put an amplifier or a pedal into the chain, select it and press **Inside** at the upper left.
2. The parts stand by the stage they belong to. Turn a value, or press the arrow of a tube or a diode and choose
   another. You hear it at once.
3. A double click on a number lets you type it, as in `47 k`.
4. **Stock** and **Mine** let you compare. A double click on a knob puts one part back, **All stock** every one.

The change belongs to this one piece in the chain. A preset keeps it.

## Put your own code in

The right side of **Inside** lists the sockets: the whole preamp, a channel, the power amp, and places between
them. Code in a socket takes the place of that piece of the circuit. To put a preamplifier of your own in front of
the stock power amp:

```
sd gear new my_preamp.cpp      # Writes a small working program
sd gear build my_preamp.cpp    # Writes my_preamp.wasm
```

`sd gear build` needs LLVM's clang++ and `wasm-ld`. Press **Load...** at the socket "Whole preamp" and choose
`my_preamp.wasm`. After you change and build it again, press **Again**.

- Your knobs follow the amplifier's. A knob you name `gain` turns with the Gain of the channel in use. The ids of an
  amplifier's knobs stand in its preset file under `"params"`.
- Code that breaks off or runs past its time goes silent, and the page says so. It cannot reach anything outside
  its own memory, so you can open a stranger's gear.
- A file that is no program is refused with the reason, and the socket keeps the stock circuit.

[The page of the runtime](../../modules/session/gear_runtime/README.md) says how a program is written, what a
sample stands for at each socket, and which functions there are. `programs/rack_preamp.cpp` in that module is a
whole preamplifier with four bands.

## Build a cabinet

Select a cabinet; it opens on **Cabinet**. The button **Speakers** opens the list of layouts, from one ten inch
speaker to four twelves, and the swatches at the right choose what the box is covered with. Drag the cabinet to turn it; **Cloth** covers the speakers.
A click on a speaker opens the list of those that fit, and **Impulse response...** puts a file of your own in that
place. The knobs set the box's measures, how far apart the speakers stand, how far its back is open, its wadding and the power it is driven with; you
hear a knob when you let it go. **Power** at off leaves the speakers clean. Turned up, a loud low note bends their sound.

To start from the cabinet an amplifier is known with, take it from **Amplifier cabinets** in the list of cabinets. An
amplifier put into a path without a cabinet brings its own. Where one stands already, the window asks whether to keep
it or take the amplifier's own.

What the box sounds like is a row on **Responses**, beside any recordings. Click the row's name to move its microphone:
which speaker, how close, how far off the middle and how far turned. A distance under zero stands behind the cabinet,
and a way off the middle under zero to the other side of the speaker. **+ Microphone** adds another. **Play a
file instead...** puts a recording in the row's place, and **Back to the computed response** takes it out again.

## Mix a cabinet

Select a cabinet and turn to its **Responses**. **+ Add a response** takes up to eight WAV files. Each has a level, a
delay, a start, a length and two cuts. **Align** brings them into step. **Export WAV...** writes the result as one
response for another program.

## Capture a cabinet of your own

1. On **Responses**, press **Capture...**, type the tone's length in seconds, choose the sample rate you record
   at, and press **Save the tone...**. 15 seconds suit most rooms, and a noisy one gains from 30.
2. Play that file through a power amplifier and the cabinet, and record it with your microphones at the same sample
   rate. Start with the volume all the way down: the tone sweeps from 20 Hz up and is loud. Leave the amplifier
   simulation, the equalizers and the compressors off, and record until the second chirp is over.
3. Drop the recordings on the window, or press **Add a recording...**.
4. **Add to this cabinet** writes one WAV file beside each recording and adds it as a response. **Write WAV** only
   writes the files. **Ready to use** suits every cabinet loader that takes 24-bit WAV files of 200 ms; **Raw** keeps the
   whole measurement for editing elsewhere.

A line under each recording says what was found: clipping, noise, a tail that was cut, or why it was refused.

## Bake it and hand it on

**Bake...** asks for a name, an author and a licence, plays the gear at three sample rates and with its knobs at
both ends, and writes one `.sushidsp` file into the folder `addons` beside the editor. Send that file. Whoever drops
it on the window finds it in the list under **Baked**, and a double click places it.

A package holds everything it needs: the parts, your code, the knobs, and for a cabinet its sounds. The amplifier it
was made from is named by its id, so the other person needs a SushiDSP that has it.
