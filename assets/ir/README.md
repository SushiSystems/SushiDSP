# Bundled cabinet impulse response

`sushidsp_host_gui` looks for `assets/ir/default_4x12.wav` next to its executable on startup and
plays it in every 4x12 a person places, in place of the computed response. The build copies this directory beside the
executable, so dropping the file here is enough.

## Requirements for `default_4x12.wav`

- A 4x12 guitar cabinet impulse response.
- Licensed CC0, or under a licence compatible with Apache License 2.0, the file ships inside
  the repository, so anything with a non-redistributable or non-commercial clause cannot go
  here.
- WAV, PCM 16/24/32-bit or 32-bit IEEE float, mono or stereo (stereo is downmixed).
- Any sample rate: `SushiDSP::IrLoader` resamples to the host rate, truncates to a bounded
  length with a raised-cosine fade-out, and normalises the mid-band level.

Record the source and its licence here when you add the file.

## Not present?

A new 4x12 plays its computed response, as cabinets of every other layout do, and the host prints nothing.
A file that is present but fails to load is reported in the log. Any response can be chosen at run
time on the cabinet's page, and the preset keeps its path and the hash of its sound.
