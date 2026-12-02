# Ready-made files

| File | Platform | Size | Load |
|---|---|---|---|
| `8bit_paintball_mpf2_v1.1.wav` | MPF-II, cassette image (44.1 kHz, 8-bit mono, 133 s) | 5.9 MB | BASIC: `LOADT` → `PBALL 02 59 OK` → `CALL 16384` |
| `8bit_paintball_mpf2_v1.1.bin` | MPF-II, raw program for `$4000–$98A4` | 22,693 bytes | Monitor: `4000.98A4R` from tape, then `4000G` |
| `8bit_paintball_apple2_v1.1.dsk` | Apple II+ / IIe, bootable 5¼" disk image (no DOS) | 140 KB | Boot it from drive 1 |

Version 1.1, built from this repo with `make wav` (MPF-II) and `make PLATFORM=apple2` (Apple II). Older versions: see the repo's tags.

Play the `.wav` from a computer or phone into the MPF-II's cassette input (use a volume about the same as for other tapes), or record it onto a cassette first.

Boot the `.dsk` in an Apple II emulator, or on a real Apple II with a Disk II controller: write it onto a floppy (for example with ADTPro) or use a drive emulator that reads `.dsk` files. See [platforms/apple2/README.md](../platforms/apple2/README.md).

SHA-256:

```
c387546bd9f2dcb634f6b2c68dfac23fb72761f567f070871ae77d4b81fcb959  8bit_paintball_mpf2_v1.1.bin
683186e41abc706d270f504f80ef39e4eab20a0853f0ad4a45e0ed952dcba1cf  8bit_paintball_mpf2_v1.1.wav
408bd148ba708de41df8fb451e82487ec79d5db8d1c1dbf75f8adcdd79caa50b  8bit_paintball_apple2_v1.1.dsk
```
