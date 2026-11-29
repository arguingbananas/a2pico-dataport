/*
 * a2pico-dataport (experimental), Core 0: check an uploaded clip when Core 1 says it's complete,
 * and keep Core 1's RAM ring filled ahead by decoding it a frame at a time. Keeps USB alive too
 * (pico_stdio_usb: `stty -F /dev/ttyACMn 1200` reboots into BOOTSEL).
 * SPDX-License-Identifier: MIT
 */
#include <string.h>
#include <stdio.h>
#include <pico/stdlib.h>
#include <hardware/sync.h>
#include <a2pico.h>
#include "board.h"
#include "clipdec.h"

static uint8_t page[A2PC_FRAME];

int main(void) {
    a2pico_init(board);
    stdio_init_all();
    a2pc_t dec;
    bool have = false;
    uint32_t seen = ring_req;
    uint32_t wr = 0;
    while (true) {
        uint32_t st = up_state;
        if (st == UP_RECEIVING || st == UP_TOO_BIG) {
            have = false;                           // Core 1 is overwriting clipbuf: hands off
        } else if (st == UP_CHECKING) {
            have = a2pc_open(&dec, clipbuf, up_len);
            memset(page, 0, sizeof page);
            wr = 0;
            ring_wr = 0;
            nframes = have ? dec.frames : 0;
            __dmb();
            up_state = have ? UP_OK : UP_BAD;
            printf("clip: %lu bytes, %s, %lu frames\n", (unsigned long)up_len, have ? "OK" : "BAD", (unsigned long)nframes);
        }
        uint32_t req = ring_req;
        if (req != seen) {                          // restart: from frame 0 again
            seen = req;
            if (have) {
                dec.pos = 0;
                dec.frame = 0;
                memset(page, 0, sizeof page);
            }
            wr = 0;
            ring_wr = 0;
            __dmb();
            ring_ack = req;
        }
        // a whole frame (8 blocks) at a time, while 8 slots are free: Core 1 serves block rd
        if (have && nframes && ring_ack == ring_req && wr + 8 <= board_rd() + RING_BLOCKS) {
            bool wrapped;
            if (!a2pc_next(&dec, page, &wrapped)) {
                have = false;
                nframes = 0;
                up_state = UP_BAD;
                continue;
            }
            for (uint32_t b = 0; b < 8; b++) {
                memcpy(ring[(wr + b) % RING_BLOCKS], page + b * BLOCK, BLOCK);
            }
            __dmb();
            wr += 8;
            ring_wr = wr;
        } else {
            tight_loop_contents();
        }
        if (reset) {
            reset = false;
            printf("RESET\n");
        }
    }
}
