# Ready-made files

| File | Platform | Size | Load |
|---|---|---|---|
| `8-bit_paintball_mpf2_v1.0.wav` | MPF-II, cassette image (44.1 kHz, 8-bit mono, 133 s) | 5.9 MB | BASIC: `LOADT` → `PBALL 02 59 OK` → `CALL 16384` |
| `8-bit_paintball_mpf2_v1.0.bin` | MPF-II, raw program for `$4000–$989E` | 22,687 bytes | Monitor: `4000.989ER` from tape, then `4000G` |

Version 1.0, built from this repo with `make wav` and tested on a real MPF-II.

Play the `.wav` from a computer or phone into the MPF-II's cassette input (use a volume about the same as for other tapes), or record it onto a cassette first.

SHA-256:

```
8670ba2b5e0e48dc861fe5d3d123a9467cb9314097b0fd368d6ec68c3de85c14  8-bit_paintball_mpf2_v1.0.bin
8240fd1cee2956c3782bdb88b961923cf48df2ddecd8f05d5ae8517e34ed5a00  8-bit_paintball_mpf2_v1.0.wav
```
