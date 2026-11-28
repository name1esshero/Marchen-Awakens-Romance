#ifndef MULTI_SIO_H
#define MULTI_SIO_H

#include "gba/types.h"
#include "gba/io_reg.h"

/*
 * Two-player link-cable transport. This is a variant of the MultiSio library
 * from Nintendo's AGB SDK: every routine reaches its state through the
 * gMultiSioArea pointer instead of a static area, and the area lives inside
 * the main runtime allocation (gRuntimeState + 8).
 *
 * Each frame the parent starts one exchange of MULTI_SIO_PACKET_HALFWORDS
 * halfwords. A packet carries a four-byte header (frame counter, error flags,
 * checksum), MULTI_SIO_BLOCK_SIZE bytes of game data, and two spare halfwords
 * that absorb an overrun.
 */

#define MULTI_SIO_PLAYERS_MAX 2
#define MULTI_SIO_BLOCK_SIZE 24
#define MULTI_SIO_PACKET_HALFWORDS 14   /* header plus data; overrunCatch excluded */
#define MULTI_SIO_SYNC_DATA 0xFEFE      /* parent's first halfword of each exchange */
#define MULTI_SIO_COUNTER_IDLE 15       /* buffer counters before the first exchange */
#define MULTI_SIO_RECV_IDLE (-1)        /* receive counter between exchanges */
#define MULTI_SIO_TIMER_COUNT 0xBFC0    /* timer 3 reload paced between halfwords */
#define MULTI_SIO_SLAVE_WAIT_MAX 255    /* frames a child waits before waking IntrWait */
#define MULTI_SIO_SYNC_FRAMES 8         /* connected frames before data is trusted */

/* The checksum field holds ~sum - MULTI_SIO_CHECKSUM_BIAS, so a packet whose
 * fourteen halfwords sum to (s16)MULTI_SIO_CHECKSUM_RESULT is accepted. */
#define MULTI_SIO_CHECKSUM_BIAS 16
#define MULTI_SIO_CHECKSUM_RESULT (-17)

/* Bits of the status word returned by MultiSioMain(). The low bits are the
 * receive-success flags and bits 8+ the connected-player flags. */
#define MULTI_SIO_RECV_ID_MASK 0x000F
#define MULTI_SIO_PARENT 0x0080
#define MULTI_SIO_CONNECTED_ID_SHIFT 8
#define MULTI_SIO_CONNECTED_ID_MASK 0x0F00
#define MULTI_SIO_HARD_ERROR 0x1000
#define MULTI_SIO_ID_OVER_ERROR 0x2000
#define MULTI_SIO_SYNC_DONE_SHIFT 15    /* set once syncCounter reaches 8 */

/* MultiSioCheckPlayer() results. */
#define MULTI_SIO_PLAYER_OK 1
#define MULTI_SIO_PLAYER_TIMED_OUT 6    /* no packet for MULTI_SIO_TIMEOUT_FRAMES frames */
#define MULTI_SIO_PLAYER_LOST 7
#define MULTI_SIO_TIMEOUT_FRAMES 90

/* MultiSioArea.type values; the parent records the SD-terminal bit. */
#define MULTI_SIO_TYPE_CHILD 0
#define MULTI_SIO_TYPE_PARENT SIO_MULTI_SD

/* The receive buffers rotate through these three roles. */
enum
{
    MULTI_SIO_RECV_BUF_CURRENT,
    MULTI_SIO_RECV_BUF_LAST,
    MULTI_SIO_RECV_BUF_CHECK,
    MULTI_SIO_RECV_BUF_COUNT,
};

#define MULTI_SIO_SEND_BUF_COUNT 2
#define SIO_MULTI_REGISTER_COUNT 4      /* REG_SIOMULTI0..3 */

/* MultiSioArea.state values. */
enum
{
    MULTI_SIO_STATE_DETECT,
    MULTI_SIO_STATE_SYNC,
    MULTI_SIO_STATE_RUNNING,
};

/** One 32-byte transfer packet. */
struct MultiSioPacket
{
    u8 frameCounter;
    u8 recvErrorFlags;      /* connected players whose last packet failed */
    u16 checksum;
    u32 data[MULTI_SIO_BLOCK_SIZE / 4];
    u16 overrunCatch[2];
};

/** Library state; 0x140 bytes, cleared as words by MultiSioInit(). */
struct MultiSioArea
{
    u8 type;                /* 00: MULTI_SIO_TYPE_PARENT or _CHILD */
    u8 state;               /* 01: MULTI_SIO_STATE_* */
    u8 connectedFlags;      /* 02: players that have ever sent a valid packet */
    u8 recvSuccessFlags;    /* 03: players whose packet passed this frame */
    u8 sendBufFull;         /* 04: nextSendBuf holds an unsent packet */
    u8 recvComplete;        /* 05: currentRecvBuf holds a full exchange */
    u8 startFlag;           /* 06: parent has started its exchange timer */
    u8 hardError;           /* 07: REG_SIOCNT error bit at the last exchange */
    u8 syncCounter;         /* 08: connected frames, saturating at 8 */
    u8 slaveWaitCounter;    /* 09: child frames since the last interrupt */
    u8 unknown0A;
    u8 frameCounter;        /* 0B: copied into each outgoing packet */
    u8 unknown0C[8];
    s32 sendBufCounter;     /* 14: next halfword index to send */
    s32 recvBufCounter;     /* 18: next halfword index to receive */
    struct MultiSioPacket *nextSendBuf;        /* 1C */
    struct MultiSioPacket *currentSendBuf;     /* 20 */
    struct MultiSioPacket *currentRecvBuf;     /* 24: one packet per player */
    struct MultiSioPacket *lastRecvBuf;        /* 28 */
    struct MultiSioPacket *recvCheckBuf;       /* 2C */
    struct MultiSioPacket sendBuf[MULTI_SIO_SEND_BUF_COUNT];  /* 30 */
    struct MultiSioPacket recvBuf[MULTI_SIO_RECV_BUF_COUNT][MULTI_SIO_PLAYERS_MAX]; /* 70 */
    u32 status;             /* 130: last value returned by MultiSioMain() */
    u16 missedFrames[MULTI_SIO_PLAYERS_MAX];   /* 134: see MultiSioCheckPlayer() */
    u8 unknown138[4];
    u8 lastRecvFlag[MULTI_SIO_PLAYERS_MAX];    /* 13C */
    u8 unknown13E[2];
};

/*
 * REG_SIOCNT and REG_SIOMLT_SEND as the SDK's SioMultiCnt record. The SDK
 * accesses this view through an ordinary (non-volatile) pointer; the ROM
 * shows that shape, with no read before the REG_SIOMLT_SEND stores.
 */
struct SioMultiCnt
{
    u16 baudRate:2;
    u16 si:1;               /* SI terminal: low on the parent */
    u16 sd:1;               /* SD terminal: high once all consoles are ready */
    u16 id:2;               /* this console's player number */
    u16 error:1;
    u16 enable:1;           /* SIO_START / busy */
    u16 unused8:4;
    u16 mode:2;
    u16 ifEnable:1;
    u16 unused15:1;
    u16 data;               /* REG_SIOMLT_SEND */
};

#define REG_SIOMULTICNT (*(struct SioMultiCnt *)REG_ADDR_SIOCNT)

extern struct MultiSioArea *gMultiSioArea;

void MultiSioInit(struct MultiSioArea *area);
void MultiSioStop(void);
void MultiSioStart(void);
void MultiSioStopTransfer(void);
u32 MultiSioMain(void *recv);
void MultiSioSendDataSet(const void *send);
u32 MultiSioRecvDataCheck(void *recv);
void MultiSioBeginFrame(void);
void MultiSioIntr(void);
u32 MultiSioCheckPlayer(u32 player);
u32 MultiSioGetHardError(void);
void MultiSioClearHardError(void);

#endif /* MULTI_SIO_H */
