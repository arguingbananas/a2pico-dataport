/*
 * a2pico-dataport (experimental). Clips are uploaded through the Apple II (a2pc
 * format) instead of built into the firmware. Core 1 (this file) serves the Apple II bus from RAM
 * only: the RAM ring of 1 KB blocks for playback, and the upload buffer for uploads. Core 0
 * (main.c) checks an uploaded clip and decodes it into the ring ahead of the player.
 *
 *   $Cn00-$CnFF  read: slot page (zeros, "A2D3" at $Cn10; not a boot ROM). Any access claims
 *                $C800 for this card; $CFFF releases it.
 *   $C800-$CBFF  read: the current 1 KB block
 *   $C0n0        write: next block (if ready; else counted as an underrun)
 *   $C0n1        write: restart the clip from block 0 (poll $C0n2 until ready)
 *   $C0n2        read: 1 when the current block is ready
 *   $C0n3/4      read: frames in the clip, low/high (0: no clip)
 *   $C0n5/6      read: underruns so far, low/high
 *   $C0n8        write: the next byte of an upload
 *   $C0n9        write: 1 = begin an upload (stops playback), 2 = commit it (Core 0 checks it)
 *   $C0nA        read: upload status: 0 no clip, 1 receiving, 2 checking, 3 clip OK, 4 clip bad,
 *                5 upload too big
 *   $C0nB/C/D    read: bytes received so far (24-bit, little-endian; $C0nB latches)
 *
 * Built on Oliver Schmidt's a2pico library and its demo (MIT).
 * SPDX-License-Identifier: MIT
 */
#include <a2pico.h>

#include "board.h"

volatile bool active;
volatile bool reset;

uint8_t ring[RING_BLOCKS][BLOCK] __attribute__((aligned(4)));
uint8_t clipbuf[CLIP_MAX] __attribute__((aligned(4)));
volatile uint32_t ring_wr;        // blocks Core 0 has filled since the last restart (Core 0 writes)
volatile uint32_t ring_ack;       // the restart request Core 0 has acted on (Core 0 writes)
volatile uint32_t ring_req;       // restart requests (Core 1 writes)
volatile uint32_t nframes;        // frames in the current clip; 0 = none (Core 0 writes)
volatile uint32_t up_len;         // upload bytes received (Core 1 writes)
volatile uint32_t up_state;       // UP_* (both cores write, at different times)
static volatile uint32_t rd;      // the block being served since the last restart (Core 0 reads it)
static const uint8_t *cur = ring[0];
static uint32_t underruns;
static uint8_t len_snap[3];

// In RAM, like everything the bus path reads: a flash (XIP) cache miss would make the read late.
static uint8_t __not_in_flash("slot_page") slot_page[256] = { [0x10] = 'A', [0x11] = '2', [0x12] = 'D', [0x13] = '3' };

static void __time_critical_func(handler)(bool asserted) {
    if (asserted) {
        a2pico_irq(false);
        active = false;
    } else {
        reset = true;
    }
}

static __always_inline bool ready(void) {
    return nframes && ring_ack == ring_req && rd < ring_wr;
}

void __time_critical_func(board)(void) {
    a2pico_resethandler(&handler);

    while (true) {
        uint32_t pico = a2pico_getaddr();
        uint32_t addr = pico & 0x0FFF;
        uint32_t io   = pico & 0x0F00;  // IOSTRB or IOSEL
        uint32_t strb = pico & 0x0800;  // IOSTRB
        uint32_t read = pico & RW_BIT;  // R/W

        if (read) {
            if (strb) {                             // the hot path: the expansion window
                if (active && addr != 0x0FFF) {
                    a2pico_putdata(cur[addr & (BLOCK - 1)]);
                }
            } else if (io) {
                a2pico_putdata(slot_page[addr & 0xFF]);
            } else {
                switch (addr & 0xF) {
                    case 0x2: a2pico_putdata(ready()); break;
                    case 0x3: a2pico_putdata(nframes & 0xFF); break;
                    case 0x4: a2pico_putdata((nframes >> 8) & 0xFF); break;
                    case 0x5: a2pico_putdata(underruns & 0xFF); break;
                    case 0x6: a2pico_putdata((underruns >> 8) & 0xFF); break;
                    case 0xA: a2pico_putdata(up_state); break;
                    case 0xB:
                        len_snap[0] = up_len; len_snap[1] = up_len >> 8; len_snap[2] = up_len >> 16;
                        a2pico_putdata(len_snap[0]);
                        break;
                    case 0xC: a2pico_putdata(len_snap[1]); break;
                    case 0xD: a2pico_putdata(len_snap[2]); break;
                }
            }
        } else {
            uint32_t data = a2pico_getdata();
            if (!io) {
                switch (addr & 0xF) {
                    case 0x0:
                        if (ring_ack == ring_req && rd + 1 < ring_wr) {
                            rd++;
                            cur = ring[rd % RING_BLOCKS];
                        } else {
                            underruns++;
                        }
                        break;
                    case 0x1:
                        rd = 0;
                        cur = ring[0];
                        ring_req++;
                        break;
                    case 0x8:
                        if (up_state == UP_RECEIVING) {
                            if (up_len < CLIP_MAX) {
                                clipbuf[up_len++] = data;
                            } else {
                                up_state = UP_TOO_BIG;
                            }
                        }
                        break;
                    case 0x9:
                        if ((data & 0xFF) == 1) {           // begin: Core 0 stops decoding first
                            nframes = 0;
                            up_len = 0;
                            up_state = UP_RECEIVING;
                        } else if ((data & 0xFF) == 2 && up_state == UP_RECEIVING) {
                            up_state = UP_CHECKING;         // Core 0 checks it and sets OK or BAD
                        }
                        break;
                }
            }
        }

        if (io && !strb) {
            active = true;
        } else if (addr == 0x0FFF) {
            active = false;
        }
    }
}

// Core 0 asks how far Core 1 has read, to know which ring slots are free.
uint32_t board_rd(void) {
    return rd;
}
