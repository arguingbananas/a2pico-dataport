# a2pico-dataport (moved)

**This project now lives in [a2picoMb-dataport](https://github.com/arguingbananas/a2picoMb-dataport).**
This repository is archived and gets no more updates.

It was an experiment: firmware that turns an [A2Pico](https://github.com/oliverschmidt/a2pico) card
into a fast data port for the Apple II, for tear-free full-screen hi-res video at 10 frames a second.
a2picoMb-dataport has the same data port in one card with a Mockingboard, so it plays music too:

- **Firmware:** its [releases](https://github.com/arguingbananas/a2picoMb-dataport/releases).
- **Clip tools and 6502 players:** its
  [`tools/`](https://github.com/arguingbananas/a2picoMb-dataport/blob/main/tools/README.md), with fixes
  that aren't in the copies here. Among them: `make SLOT=n` is ignored here (every program is built for
  slot 5), and two of the players hang the Apple II when the card holds no clip for them.
- **Problems, including security ones:** please report them
  [there](https://github.com/arguingbananas/a2picoMb-dataport), not here.

The last README for the stand-alone firmware is in this repository's history, at
[440bc74](https://github.com/arguingbananas/a2pico-dataport/blob/440bc74/README.md).

MIT licensed (see LICENSE).
