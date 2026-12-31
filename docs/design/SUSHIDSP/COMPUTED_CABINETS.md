# Computed cabinets

A cabinet whose speakers, box and microphones are computed from their physics and compiled into the
impulse response the cabinet node already plays. Phases 24 and 25 of [the SushiDSP design](README.md). The
recipe it extends is in [the cabinets](CABINETS.md), its page in
[the workshop](../GUI_UX_REDESIGN/WORKSHOP.md), and what the room hears of an open back in
[the room's path](../ROOM/PATH.md).

## Problem

Until this phase a cabinet was a list of recordings. Its box, its number of speakers and its back were
pictures: choosing a 1x12 in place of a 4x12 changed the drawing and the room's geometry, and the sound
stayed the same. No response ships in `assets/ir`, so a new cabinet passed the amplifier on unfiltered.

The owner asked on 2026-12-31 for cabinets that are tuned as the other gear is: a layout is chosen, speakers
are put into it, the back is open or closed and is simulated as well as the front, and a speaker is either
computed or a recording.

## Can a computed speaker be compiled into a response?

Its linear part can, and that part is the sound of a cabinet at any level. The motor, the bending
cone, the air in the box, the back, the way round the box and the microphone are linear and do not
change with time, so one impulse response holds all of them exactly. It costs the audio thread what a
file costs.

What depends on the level cannot. The magnet's pull weakens as the coil leaves the gap and the suspension
stiffens, so a loud low note bends its own wave. `SpeakerExcursion` computes that on the CPU, sample by sample,
ahead of the convolution. Yeh, Bank and Karjalainen measured a guitar speaker and came to the same split:
the linear response carries the sound, and the distortion is small and falls with frequency
([DAFx 2008](https://ccrma.stanford.edu/~dtyeh/cabinet08/dafx08cabinet.pdf)).

## The recipe

`CabinetDesign` gains two optional parts. A recipe without them reads and sounds as before.

| Part | Holds |
| --- | --- |
| `CabinetBuild` | Layout, width, height, depth, distance between the speakers, open share of the back, wadding, power, and one `CabinetSpeaker` per place |
| `CabinetSpeaker` | A computed model by its id; a file, when named, plays in its place |
| `ComputedMicrophone` on a response | Speaker, way off the middle to either side, distance, angle, side of the cabinet, capsule |

A response with a microphone and no file is computed. Naming a file on it plays the file, and the microphone
stays in the recipe, so taking the file out brings the computed response back. Every other setting of a
response, from its level to its cuts, works on both alike.

`CabinetDesign::finish` names what the box is covered with. It is a picture and no sound; empty, the cabinet
is dressed like the amplifier that feeds it.

The distance runs from the middle of one speaker to the middle of the next, across and up alike.
`within_limits()` holds it between the layout's own figure, below which two baskets touch, and what the box
leaves room for. A smaller box therefore moves the speakers together. Two speakers farther apart cancel each
other at a lower frequency beside the axis, and every speaker sits elsewhere among the standing waves of the box.

## The chain

```
CabinetBuild -> ConeModel per speaker -+
                CavityModel -----------+-> solve_cabinet -> CabinetMotion
                                                                 |
ComputedMicrophone ------------------> hear_cabinet -> response_of -> CabinetSource
```

`solve_cabinet` couples coils, cones, air and back in one system at each frequency, for 1 V on every
speaker. `hear_cabinet` adds up what each moving ring and each patch of the back sends to the
microphone. `CabinetCompiler` keeps the last 4 boxes and 32 responses, so a microphone that moves does not solve
the box again. The spectrum is solved at 48 kHz over 8192 samples, at fewer frequencies where it is
smooth, and rolls off from 16 to 20 kHz.

Best of the runs of `sd bench CabinetCompiler` on the owner's PC, on the control thread:

| Cabinet | A new box | A moved microphone |
| --- | --- | --- |
| 1x12, closed | 15.0 ms | 7.6 ms |
| 1x12, open | 24.6 ms | 8.8 ms |
| 4x12, closed | 32.2 ms | 19.2 ms |
| 4x12, open | 123.7 ms | 24.4 ms |

On the audio thread `SpeakerExcursion` takes 19.8 ns a sample, 0.10 % of one core at 48 kHz, and nothing at 0 W.

### The loudspeakers

Ten models carry names of our own. The first five are built from data sheets that give the motor and the mass.

| Model | Data of | fs | Re | Bl | Mms | Sd | Xmax |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Regent 75 | [Eminence The Governor](https://eminence.com) | 101 Hz | 6.81 ohm | 15.3 Tm | 32.0 g | 519.5 cm² | 1.2 mm |
| Moss 50 | [Eminence Private Jack](https://eminence.com) | 96 Hz | 7.01 ohm | 13.5 Tm | 31.0 g | 519.5 cm² | 1.2 mm |
| Lakeshore 50 | [Jensen C12N](https://www.jensentone.com) | 113 Hz | 6.05 ohm | 10.46 Tm | 29.9 g | 490.9 cm² | 1.0 mm |
| Lakeshore 40A | [Jensen P12Q](https://www.jensentone.com) | 90.5 Hz | 5.6 ohm | 5.88 Tm | 26.8 g | 490.9 cm² | 1.0 mm, assumed |
| Lakeshore 25 | [Jensen C10R](https://www.jensentone.com) | 96.6 Hz | 6.7 ohm | 6.42 Tm | 17.6 g | 330.1 cm² | 0.8 mm |
| Vanguard 60 | [Celestion Vintage 30](https://celestion.com/productpdf.php?id=888) | 75 Hz | 7.3 ohm | 15.7 Tm, computed | 29.0 g, estimated | 519.5 cm², assumed | 1.2 mm, assumed |
| Arena 75 | [Celestion G12T-75](https://celestion.com/productpdf.php?id=898) | 85 Hz | 6.77 ohm | 11.8 Tm, computed | 32.0 g, estimated | 519.5 cm², assumed | 1.2 mm, assumed |
| Onyx 90 | Celestion Custom 90, by its dealers' listings | 85 Hz | 6.9 ohm | 15.5 Tm, computed | 33.0 g, estimated | 519.5 cm², assumed | 1.2 mm, assumed |
| Voyager 300 | [Electro-Voice EVM12L](https://media.tubetown.net/info/datenblaetter/misc/evm12l-data.pdf) | 55 Hz | 5.4 ohm | 16.5 Tm, computed | 35.7 g, computed | 500 cm² | 3.3 mm |
| Foundry 75 | [Peavey Sheffield Pro 1200+](https://peavey.com/product/sheffield-pro-1200/) | 53.2 Hz | 5.21 ohm | 13.89 Tm | 50.0 g | 520 cm² | 3.6 mm |

Celestion publishes the resonance, the resistance and the loudness of a guitar speaker, and neither its motor nor
its moving mass. The loudness at 1 m and 1 W fixes the ratio of the two through the reference efficiency of Thiele
and Small, `Bl/Mms = sqrt(eta * Re * 2 pi c / rho) / Sd`. The mass itself is an estimate from comparable drivers: a
[WGS Retro 30](https://wgsusa.com/retro30) has 27.7 g. The mechanical Q of 10.9 is the mean of that speaker and the
[WGS Veteran 30](https://wgsusa.com/vet30). A heavier guess with a stronger motor would be as loud and would break up
differently, so those three are nearer to a kind of speaker than to a measured one.

The EVM12L sheet contradicts itself: it states an efficiency of 4.3 %, and its own figures give 5.5 %. The model
keeps the stated loudness. The Sheffield Pro is the maker's published driver of that name; that the guitar cabinet
holds the same one is not confirmed.

The sheets name neither a coil's mass, a cone's angle nor its paper, so those are assumed. The coil's
impedance rises with the frequency to the power 0.69, the middle of the 0.6 to 0.7 that
Leach's lossy-inductor model finds in measured drivers.

### The ready-made cabinets

`stock_cabinets()` in the host lists three plain boxes and six modelled on the cabinet a player finds under, or
round, the amplifier.

| Cabinet | Modelled on | Width x height x depth | Speakers | Back |
| --- | --- | --- | --- | --- |
| Of the JMC 80 and the JMC 90 | [Marshall 1960A](https://www.marshall.com/us/en/product/1960a-4x12-angled-cabinet) | 770 x 755 x 365 mm | 4 Arena 75 | Closed |
| Of the HV-4 | [Diezel 412FV](https://www.wolfmusiccompany.com/products/diezel-412fv-4x12-front-loaded-cabinet-4-x-celestion-vintage-31) | 737 x 756 x 362 mm | 4 Vanguard 60 | Closed |
| Of the 5051 | [Peavey 412, measures of the 6505's](https://frontend-rel.gak.co.uk/en/peavey-6505-412-straight/42788) | 762 x 822 x 360 mm | 4 Foundry 75 | Closed |
| Of the Mark IIK | [Mesa/Boogie Mark IIC+ 1x12 combo](https://www.guitarcenter.com/Open-Box/MESA-Boogie/Mark-IIC-1x12-Tube-Guitar-Combo-Amp.gc) | 476 x 464 x 286 mm | 1 Voyager 300 | Half open |
| Of the Mark VK | [Mesa/Boogie Mark V 1x12 combo](https://www.gibson.com/products/mesa-boogie-mark-v-1x12-combo-black-bronco) | 578 x 476 x 292 mm | 1 Onyx 90 | Half open |
| Of the Rektifiers and the Triple Krown | [Mesa/Boogie Rectifier Standard 4x12](https://www.gibson.com/products/mesa-boogie-4x12-rectifier-standard-straight-cabinet-black-bronco) | 765 x 835 x 362 mm | 4 Vanguard 60 | Closed |

The outer measures are published. The distance between the speakers, the share of the back that is open and the wadding
are not, and are assumed. The 1960A's slanted upper half is modelled straight. A combo's box holds the amplifier's
chassis as well, which the model leaves out. The Mark IIC+ was sold with more than one speaker, and its open back is
taken from pictures of the kind; the pairs of the JMC 90 and the Triple Krown follow what the makers sold at the time and no
statement of theirs. The earliest 1960A of the JMC 80's years held a 65 W speaker, and the 75 W one came after it.

### The cone

A rigid piston cannot sound like a guitar speaker, whose upper mids are the cone bending. `ConeModel` cuts the
dust cap and the cone into 48 conical shell elements that stretch and bend. The coil drives the neck; the
suspension holds the neck and the rim. The paper's thickness is what the data sheet's moving mass leaves for
it.

| Figure | Value | From |
| --- | --- | --- |
| Elasticity, density and lateral contraction of the paper | 2.26 GPa, 473 kg/m³, 0.3 | [Kim et al., 1997](https://www.witpress.com/Secure/elibrary/papers/COMAC97/COMAC97018FU.pdf), who model a cone as shells |
| Loss of the paper | 0.05 | Assumed; no published figure for guitar cones was found |
| Loss of the edge | 0.15 | Within the 0.11 to 0.18 measured on suspensions (ISMA 2016) |
| Half angle of the cone, share of the stiffness at the rim | 58 degrees, one half | Assumed |

### The box and its back

`CavityModel` treats the box as a duct from the baffle to the back with its cross modes, so standing waves
between the walls are there as well as the spring of the air. A closed back is a hard wall. An open one is a
grid of patches about 14 cm wide that move with the air and radiate, each hearing the others. The opening is a
band across the middle of the back, as on an open combo, and takes any share from 0 to 1. Wadding raises the
absorption of the walls from 0.08 to 0.58.

The patches couple through the average of 16 points on each, a patch with itself included. Taking each patch for
one point made the resistance of the back negative above 1.9 kHz, and an open back then gave the cones energy and
rang at 2 kHz.

A cone does not move the air of the box directly. Behind it lies a pocket, a cone's volume less the magnet, and then
the windows of the basket, taken as eight that open half of the cone's area. Together they pass the lows and take the
treble from about 1.6 kHz up, which is why an open back sounds dull from behind. The mass of that air is part of the data sheet's
moving mass, so the cone's paper is made lighter by it.

The back is solved in the same system as the front, and a microphone behind the cabinet goes through the same
arithmetic as one before it.

### The way to a microphone

Each ring of a cone and each patch of the back is heard from 16 points. Sound that has to go round the box takes the shortest way over a
side panel, and the box shadows it as a rigid sphere of the same volume would (`SphereDiffraction`). Aarts and
Janssen showed that such a sphere matches a measured loudspeaker in a real box
([JAES 2011](https://nuhagphp.univie.ac.at/janssen/data/p182b.pdf)). The sphere supplies the 6 dB a baffle
loses towards the bass. It leaves out the ripple of sharp edges.

A cardioid or figure-of-eight capsule hears the pressure gradient as well, and so gains bass up close.

### The driven speaker

`SpeakerExcursion` follows the coil with the motor and the suspension of the first computed speaker, stiffened by
the air of a closed box. The motor keeps 70 % of its strength, and the suspension 75 % of its give, at the data
sheet's Xmax plus 2 mm. It returns the voltage a linear speaker would need to move the same way, so the linear
response behind it stays valid. **Power** sets what a full-scale sine carries and starts at 0, which passes every
sample unchanged.

## The levels it gives

At 1 m and 2.83 V, averaged over a third of an octave, a 1x12 of the Lakeshore 50 gives 91 to 95 dB from 200 to 800 Hz,
102 dB at 2 kHz, 90 dB at 4 kHz and 68 dB at 8 kHz. That is the peak in the upper mids and the fall above 5 kHz
that guitar speakers are known by. 5 cm behind its half open back 119 dB at 200 Hz falls to 77 dB at 4 kHz, where 5 cm
in front still gives 105 dB.

## What is not true to life

| Left out | What it means |
| --- | --- |
| A recording's own box and microphone | They are in the file. The box's knobs change neither it nor its place, and a recorded speaker heard from behind still plays its front |
| Level between responses | Each response is brought to one loudness, as a file is, so front against back is a knob and no result |
| The load on the amplifier | A power stage keeps the impedance its drawing was solved with |
| Ripple from sharp edges, grille cloth, vibrating walls | The box is a sphere to the outside and stiff wood to the inside |
| Cones that load each other from the front | They are coupled through the box alone |
| Different speakers at different levels of drive | Every speaker gets the same voltage, and one stands for all in the driven part |
| Subharmonics of the cone, a coil that warms up, Doppler shift | Yeh and others name them; none is computed |
| The measured cabinet itself | No response has been compared with a recording of a real cabinet. A data sheet and an impulse response of the same speaker in a known box would settle how close it is |

## Alternatives set aside

- **Solving the cabinet live, sample by sample.** The linear part would sound the same and cost a set of
  resonators for each speaker.
- **A sharp-edged box by a boundary element method.** It gives the edge ripple the sphere leaves out and takes
  minutes for each change of a measure.
- **Volterra kernels** for the level's part. They must be measured on a speaker, and a changed box needs new ones.
- **A speaker model for each shipped cabinet as a recorded response.** No response with a licence that allows it
  is in the tree.

## Tests

| Promise | Oracle |
| --- | --- |
| A speaker is as loud as its data sheet says | The reference efficiency of Thiele and Small |
| A cone far below break-up moves as the data sheet's piston | The lumped mass, spring and friction |
| The air pushes the coil as the coil pushes the air | Reciprocity |
| A closed box is a spring of its volume and raises the resonance by it | Thiele and Small's formula |
| What a cone pushes in leaves through an open back | Conservation of volume |
| An open back never gives a cone energy | Its resistance is never negative |
| The basket keeps the treble from the back | A second-order low-pass at 1.6 kHz |
| A microphone close behind hears a patch as a surface | The same patch cut into 16 |
| The sphere's gain at low frequencies | Laplace's series for a source on a sphere |
| A source close to the baffle | The field of a source in a wall |
| A driven speaker is clean when quiet and adds a third harmonic to a loud low note | The harmonic's size |
