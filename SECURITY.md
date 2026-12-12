# Security

## Reporting a vulnerability

Please report security problems privately, not in a public issue: on GitHub, open the
repository's **Security** tab and choose **Report a vulnerability**
(<https://github.com/arguingbananas/a2pico-dataport/security/advisories/new>). Include what you
found, how to reproduce it, and which commit you used.

This is an experiment maintained by one person in their spare time. You'll get a first reply
within 14 days, and a fix or a plan for one once the problem is understood. Only the `main`
branch is supported.

## What the firmware and tools trust, and what they don't

- **The card takes clips only from the Apple II bus.** An upload is checked before it is used: the
  header (format, frame count, length within the buffer) and a CRC-32 over the payload. The
  card's decoder (`firmware/clipdec.c`) checks every run against the frame and the payload, and
  refuses a malformed frame rather than writing past its buffers.
- **USB carries no data to the firmware.** Its serial port only offers the 1200-baud reboot into
  the RP2350's boot loader (for updates in place). Anyone who can reach the card's USB, or press
  its BOOTSEL button, can replace the firmware: keep its USB on a machine you control.
- **The Apple II has no memory protection.** Programs uploaded to it, these tools' players
  included, can do anything on it. The players check what they read from the card: `dpplayd`
  stops instead of writing outside the hi-res page if the clip's byte stream gets out of step.
- **The host tools** (`tools/*.py`) read files you give them and talk to the Apple II through an
  a2kit receiver; they evaluate no input as code and pass external programs (ffmpeg, cc65) their
  arguments as a list.
- **Not in scope:** the Apple II's own ROMs and hardware, the A2Pico hardware and its boot loader,
  the a2pico library and the Pico SDK (report those upstream), and the computer the tools run on.
