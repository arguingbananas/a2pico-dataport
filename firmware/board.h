#include <stdbool.h>
#include <stdint.h>
#define BLOCK 1024                          // $C800-$CBFF: clear of $CFFF, which releases the window
#define RING_BLOCKS 64                      // 64 KB of RAM: 8 frames ahead
#define CLIP_MAX (320 * 1024)               // the largest a2pc clip an upload can hold
enum { UP_NONE, UP_RECEIVING, UP_CHECKING, UP_OK, UP_BAD, UP_TOO_BIG };
extern volatile bool active, reset;
extern uint8_t ring[RING_BLOCKS][BLOCK];
extern uint8_t clipbuf[CLIP_MAX];
extern volatile uint32_t ring_wr, ring_ack, ring_req, nframes, up_len, up_state;
uint32_t board_rd(void);
void board(void);
