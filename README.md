# a2pico-dataport

**Experimental.** Firmware that turns an [A2Pico](https://github.com/oliverschmidt/a2pico) card
(Raspberry Pi Pico 2 on the Apple II bus) into a fast data port: the card holds a clip in its RAM
and hands it to the 6502 a kilobyte at a time, so an Apple II+ can play full-screen hi-res video
at 10 frames a second, tear-free, with no serial line in the loop.

On a 1979 Apple II+ (48K) with an A2Pico2 Lite W in slot 5:

| | measured |
|---|---|
| 6502 copying from the card | 12.1 full hi-res screens a second, **97 KB/s** (the serial line: 11.5 KB/s) |
| `hello_apple.gif` from [a2kit](https://github.com/arguingbananas/a2kit), 319 frames | every frame for exactly 6 fields (10 fps), 0 card underruns |
| tearing (grabber, 935 captures) | **0** captures more than 1% off a real frame |
| data integrity | 40 of 40 frames read back byte for byte (first version, frames built in), and the last frame of every run |

The demo clip is `hello_apple.gif` titled A2PICO, with its birds redrawn as seagulls (`demo/make_gulls.py`).

## How it works

- **The card** (`firmware/`): Core 1 serves the bus from RAM only. Its expansion window
  (`$C800-$CBFF`) shows the current 1 KB block of a 64 KB ring; Core 0 decodes the uploaded clip
  into the ring a frame ahead. Nothing on the bus path reads flash (a cache miss would make a read
  miss its ~350 ns window); window reads take ~21 cycles at 200 MHz from the select edge's FIFO
  entry to data on the bus (measured on the built ELF in an emulated Cortex-M33).
- **Clips** (`tools/a2pc.py`): each frame stored as its XOR with the previous frame, run-length
  coded, with a CRC-32. `hello_apple.gif`: 2.5 MB of hi-res pages, 210 KB as a clip.
- **Uploads go through the Apple II**, so the card never leaves the slot: the host sends 32 KB at
  a time into Apple RAM with [a2kit](https://github.com/arguingbananas/a2kit)'s receiver (checked
  packets), and `tools/dpup.s` passes it to the card. The card checks the CRC before playing.
- **Playback** (`tools/dpplay2.s`): the 6502 copies each frame into the hidden hi-res page, puts
  `$9B` back into that page's screen holes, waits for the start of the vertical blank the way
  a2kit's video player does on a II+ (the floating bus shows hole bytes only in the top third and
  the blank), then flips.

### Card registers (slot n)

| Address | |
|---|---|
| `$Cn00-$CnFF` | read: slot page (`A2D3` at `$Cn10`; not a boot ROM). Any access claims `$C800`; `$CFFF` releases it |
| `$C800-$CBFF` | read: the current 1 KB block |
| `$C0n0` | write: next block (counted as an underrun if not ready) |
| `$C0n1` | write: restart the clip; then poll `$C0n2` |
| `$C0n2` | read: 1 when the current block is ready |
| `$C0n3/4` | read: frames in the clip (0: none) |
| `$C0n5/6` | read: underruns |
| `$C0n8` | write: the next byte of an upload |
| `$C0n9` | write: 1 begin an upload, 2 commit it |
| `$C0nA` | read: upload status: 0 none, 1 receiving, 2 checking, 3 OK, 4 bad, 5 too big |
| `$C0nB-D` | read: bytes received (`$C0nB` latches) |

`dpplay2.s` claims the window by reading `$Cn10`, which also works with the combined Mockingboard + data port
firmware ([a2picoMb-dataport](https://github.com/arguingbananas/a2picoMb-dataport)), where only `$Cn10-$Cn3F` claims it.

## Using it

You need [a2kit](https://github.com/arguingbananas/a2kit) (its receiver on the Apple II and its
Python tools; run the tools below from an a2kit checkout), cc65, and for the firmware the Pico
SDK 2.2 and an ARM toolchain.

```bash
# firmware
cd firmware && PICO_SDK_PATH=/path/to/pico-sdk cmake -B ../build -DCMAKE_BUILD_TYPE=Release && cmake --build ../build
# copy build/a2pico-dataport.uf2 to the card (BOOTSEL, or `stty -F /dev/ttyACM0 1200` once this firmware is on it)
make                                    # tools/dpplay2.bin, tools/dpup.bin (SLOT=5 by default)

# from an a2kit checkout, with the card in slot 5 and the receiver running:
python3 PATH/tools/gif2clip.py clip.gif clip.a2pc --raw clip.bin
python3 PATH/tools/dpload.py --port /dev/ttyS0 clip.a2pc           # ~50 s for 210 KB
python3 PATH/tools/dpplay2_run.py --port /dev/ttyS0 --clip clip.bin --frames 319
```

### Pinned upstreams

The firmware build uses fixed commits of the code it pulls in, so a change upstream (or a moved tag)
can't slip into a build unnoticed:

- the [a2pico](https://github.com/oliverschmidt/a2pico) library: `A2PICO_COMMIT` in
  `firmware/CMakeLists.txt` (`-DA2PICO_SRC=PATH` builds against a local copy instead);
- the Pico SDK in CI: `ref:` in `.github/workflows/ci.yml` (2.2.0's commit).

To move one: look up the new commit (`git ls-remote https://github.com/oliverschmidt/a2pico.git main`),
read what changed, put the full hash in, rebuild, and check the card (`dpload.py`, `dpplay2_run.py`)
before committing.

The clip stays in the card's RAM until power-off. The A2Pico2 Lite W feeds its USB 5 V line from
the Apple II's +5 V through a diode (for USB-host use); when it's in a slot and connected to a
computer, put a USB power blocker in the cable.

## Music video: with the Mockingboard, and with the Apple II decoding

With a firmware that is a Mockingboard and a data port in one card ([a2picoMb-dataport](https://github.com/arguingbananas/a2picoMb-dataport): a2picoMb with this data
port added; download `a2picoMb-USB-DEV-DP_<release>.uf2` from its
[releases](https://github.com/arguingbananas/a2picoMb-dataport/releases)), the 6502 can play the
clip and music together. The music
(`tools/mvtrack.py`: an original I-vi-IV-V tune arranged for the 319 frames) is a track of AY register
writes in Apple RAM, made after each flip, so it is locked to the picture.

- `tools/dpplaymv.s`: dpplay2 plus the track. The card decodes; the 6502 copies 8 KB a frame.
- `tools/dpplayd.s`: **the Apple II decodes.** The card only serves the clip as a byte stream
  (`$C0nE` read: next byte, `$C0nF` write: rewind). `tools/a2pd.py` codes each frame as the bytes that
  differ from frame k-2 (the hidden page holds it), as tokens the 6502 applies straight into the page.
  Frames are timed with the Mockingboard's VIA timer 2 (decoding takes 0.1-4.6 fields), and a guard
  stops the player cleanly if the stream ever got out of step: a run may not reach the end of the
  page, and each frame ends with a sync byte.

```bash
python3 PATH/tools/a2pd.py clip.bin clip.a2pd                # version 2 clip: the Apple II decodes it
python3 PATH/tools/dpload.py --port /dev/ttyS0 clip.a2pd     # (or clip.a2pc for dpplaymv)
python3 PATH/tools/dpplaymv_run.py --port /dev/ttyS0 --clip clip.bin --out DIR --player dpplayd
```

`dpplaymv_run.py` records the grabber and the card's USB audio (Linux, PipeWire) and muxes them into
`DIR/musicvideo.mkv`; `tools/mvcheck.py` checks the soundtrack's melody against the score.

On the II+ (gull clip, 319 frames):

| | dpplaymv (card decodes) | dpplayd (Apple II decodes) |
|---|---|---|
| frame rate | 9.92 fps | 9.92 fps |
| last frame, tearing | exact, none | exact, none |
| melody notes on time | 102 of 102 | 102 of 102 |
| 6502 time left at 10 fps | ~12% | ~83% |
| clip / upload | 210 KB / 53 s | 282 KB / 70 s |
| a bad read | one wrong byte for a frame | the player stops cleanly |

## Tests

- `make test`: the a2pc format round trip on a synthetic clip, in Python and in the card's C
  decoder (`firmware/clipdec.c`, built for the host).
- `make test` also checks `a2pd.py` (round trip, sync bytes, no run on a screen hole).
- `tools/sim_dpup.py CLIP.a2pc` and `tools/sim_dpplay2.py CLIP.bin`: the 6502 upload relay and
  the player in py65, against models of the card (and of the II+ floating bus).
  `tools/sim_dpplaymv.py CLIP.bin` and `tools/sim_dpplayd.py CLIP.a2pd CLIP.bin` do the same for the
  music video players (AY state after every frame, flip timing; `CORRUPT=N` / `CORRUPT=+N` drops or
  doubles a stream byte to exercise the guard).
- `tools/stream_probe.py CLIP.a2pd`: reads the card's byte stream from the 6502 and compares it.
- On the Apple II: `dpplay2_run.py` checks underruns, vertical-blank give-ups and the last frame;
  with `--record` and `tools/score_recording.py` a USB video grabber scores every capture.

## Status

An experiment that works: it has played the clip on one Apple II+. Next: keep clips in the card's
flash so they survive power-off, faster uploads and a2kit commands for it. The firmware that is a Mockingboard
([a2picoMb](https://github.com/shunkita/a2picoMb)) and a data port at once is now its own project,
[a2picoMb-dataport](https://github.com/arguingbananas/a2picoMb-dataport) (first release 2026-12-11-dp1).

## Credits

Built on Oliver Schmidt's [a2pico](https://github.com/oliverschmidt/a2pico) library and its demo
firmware (MIT). Made with [Claude Code](https://claude.com/claude-code) (AI-assisted).

MIT licensed (see LICENSE).
