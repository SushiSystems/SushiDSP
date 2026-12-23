# Modules

A module is one library under `modules/<tier>/<module>/` with its own `README.md`. The README
says which class owns which block, which constants and approximations the module carries, and
where it departs from the design spec. This page links to those READMEs and states nothing
else about a module.

The tiers, lowest first, are `nodes`, `catalog` and `session`. A module may include its own
tier and the ones below it; `sushicore.tools.layering.check_layering` holds the order in
`K_TIER_ORDER` and checks it.

## `nodes`

| Module | Registered as | What it is |
| --- | --- | --- |
| [`cabinet`](../../modules/nodes/cabinet/README.md) | `sushidsp.cabinet` | Cabinet impulse-response convolution |
| [`capture`](../../modules/nodes/capture/README.md) | none | Recording takes and playing them back |
| [`master`](../../modules/nodes/master/README.md) | none | The end of a mix: a true-peak ceiling and a loudness meter |
| [`dt3`](../../modules/nodes/dt3/README.md) | `sushidsp.dt3` | DT-3 digital delay |
| [`hv4`](../../modules/nodes/hv4/README.md) | `sushidsp.hv4` | HV-4, channel 3 |
| [`jmc80`](../../modules/nodes/jmc80/README.md) | `sushidsp.jmc80` | JMC 80 |
| [`mark2k`](../../modules/nodes/mark2k/README.md) | `sushidsp.mark2k` | Mark IIK, lead mode |
| [`amp5051`](../../modules/nodes/amp5051/README.md) | `sushidsp.amp5051` | 5051, lead channel |
| [`microphone`](../../modules/nodes/microphone/README.md) | `sushidsp.microphone` | A microphone as a rig element: pattern, proximity, polarity and the room flag |
| [`room`](../../modules/nodes/room/README.md) | `sushidsp.room` | One room holding up to three cabinets, a listener and up to eight microphones |
| [`routing`](../../modules/nodes/routing/README.md) | `sushidsp.splitter`, `sushidsp.mixer`, `sushidsp.pan`, `sushidsp.channel_strip`, `sushidsp.stereo_strip`, `sushidsp.bus` | The rig graph's routing nodes and the mixer's strips and buses |
| [`program_eq`](../../modules/nodes/program_eq/README.md) | `sushidsp.program_eq` | Program EQ, a passive equalizer as a rack unit |
| [`fet_limiter`](../../modules/nodes/fet_limiter/README.md) | `sushidsp.fet_limiter` | FET Limiter, a feedback limiter as a rack unit |
| [`tubedreamer`](../../modules/nodes/tubedreamer/README.md) | `sushidsp.tubedreamer` | Tube Dreamer overdrive |

## `catalog`

| Module | What it is |
| --- | --- |
| [`node_registry`](../../modules/catalog/node_registry/README.md) | The product catalogue, `node_registry()` and `make_node()` |

## `session`

| Module | What it is |
| --- | --- |
| [`rig_preset`](../../modules/session/rig_preset/README.md) | Rig presets as JSON |
