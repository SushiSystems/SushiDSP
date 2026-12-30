# `modules/foundation/io`

Impulse responses, WAV files, SHA-256 and Base64.

## Owns

- `modules/foundation/io/include/SushiDSP/foundation/io/audio_file_writer.hpp`
- `modules/foundation/io/include/SushiDSP/foundation/io/base64.hpp`
- `modules/foundation/io/include/SushiDSP/foundation/io/in_memory_audio_file_writer.hpp`
- `modules/foundation/io/include/SushiDSP/foundation/io/io_log_category.hpp`
- `modules/foundation/io/include/SushiDSP/foundation/io/ir.hpp`
- `modules/foundation/io/include/SushiDSP/foundation/io/ir_loader.hpp`
- `modules/foundation/io/include/SushiDSP/foundation/io/response_conditioning.hpp`
- `modules/foundation/io/include/SushiDSP/foundation/io/sha256.hpp`
- `modules/foundation/io/include/SushiDSP/foundation/io/wav_file.hpp`
- `modules/foundation/io/include/SushiDSP/foundation/io/wav_writer.hpp`

## Depends on

`math` and `log` (same tier).

## Writing WAV files

`WavWriter` writes 16-bit and 24-bit whole numbers and 32-bit floats. A 24-bit file with an odd number of data
bytes ends in the pad byte RIFF asks for, which the data chunk's size leaves out.

## Bytes as text

`base64_of()` writes bytes as RFC 4648 says, with padding, and `bytes_of_base64()` reads them. A text whose
length is no multiple of four, or with a character outside the alphabet, gives nothing back.

## Logging

The module logs under `K_IO_LOG_CATEGORY`. `IrLoader::prepare` writes one `INFO` naming both
rates when it resamples an impulse response, and one `WARN` naming the impulse response's length
and the limit when `max_length_ms` cuts its tail. A response at the target rate and inside the
limit writes nothing.

## Notes cited from the source

A comment in this module's files states one invariant and names this file. The reasoning
behind each invariant follows, under the name of the file that cites it.

## Designs

<!-- designs:begin -->
- [SUSHIDSP](../../../docs/design/SUSHIDSP/README.md): The standalone amp and pedal simulation framework: the rig graph, the DSP math library, the amplifiers and the studio, timeline and room paths.
<!-- designs:end -->
