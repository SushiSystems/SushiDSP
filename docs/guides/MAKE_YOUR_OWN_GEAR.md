# Make your own gear

**Describes:** `applications/host_gui/ui/workbench_page.cpp`, `cli/sushidsp/services/gear.py`

How to change an amplifier or a pedal, put code of your own into it, or start one from nothing, and hand it to
other people as one file. Start the editor with `sd host`.

## Change a part

1. Put an amplifier or a pedal into the chain, select it and press **Inside** at the upper left.
2. The parts stand by the stage they belong to. Turn a value, or press the arrow of a tube or a diode and choose
   another. You hear it at once.
3. **Stock** and **Mine** let you compare. A double click puts one part back, **All stock** every one.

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

## Start from nothing

Choose **Blank Pedal** or **Blank Amp** in the list of gear. It passes the sound on until you load code
into it, and then shows a knob for each of yours, up to sixteen.

## Mix a cabinet

Select a cabinet and press **Responses**. **+ Add a response** takes up to eight WAV files. Each has a level, a
delay, a start, a length and two cuts. **Align** brings them into step. **Export WAV...** writes the result as one
response for another program.

## Bake it and hand it on

**Bake...** asks for a name, an author and a licence, plays the gear at three sample rates and with its knobs at
both ends, and writes one `.sushidsp` file into the folder `addons` beside the editor. Send that file. Whoever drops
it on the window finds it in the list under **Baked**, and a double click places it.

A package holds everything it needs: the parts, your code, the knobs, and for a cabinet its sounds. The amplifier it
was made from is named by its id, so the other person needs a SushiDSP that has it.
