/*
 * Two-player link-cable transport: a variant of the AGB SDK MultiSio library.
 *
 * The parent (the console whose SI terminal is low) paces each exchange with
 * timer 3 and sends MULTI_SIO_SYNC_DATA followed by its current packet; every
 * console stores the halfwords it receives into currentRecvBuf from the serial
 * interrupt. MultiSioMain() then validates the completed packets once a frame.
 * See docs/decompilation-notes.md ("MultiSio link library").
 */
#include "gba/types.h"
#include "gba/bios.h"
#include "gba/io_reg.h"
#include "multi_sio.h"

#include "rom_section.h"

#define MULTI_SIO_AREA_WORDS (sizeof(struct MultiSioArea) / sizeof(u32))
#define MULTI_SIO_BLOCK_WORDS (MULTI_SIO_BLOCK_SIZE / sizeof(u32))

/**
 * @brief Install and clear the MultiSio area and select multi-player mode.
 * @param area Storage for the library state.
 */
AT("000046B0") void MultiSioInit(struct MultiSioArea *area)
{
    vu32 zero;

    gMultiSioArea = area;

    REG_IME = 0;
    REG_IE &= ~(INTR_FLAG_SERIAL | INTR_FLAG_TIMER3);
    REG_IME = 1;

    REG_RCNT = 0;
    REG_SIOCNT = SIO_MULTI_MODE;
    REG_SIOCNT |= SIO_INTR_ENABLE | SIO_115200_BPS;

    zero = 0;
    CpuSet((void *)&zero, area, CPU_SET_SRC_FIXED | CPU_SET_32BIT | MULTI_SIO_AREA_WORDS);

    gMultiSioArea->sendBufCounter = MULTI_SIO_COUNTER_IDLE;
    gMultiSioArea->recvBufCounter = MULTI_SIO_COUNTER_IDLE;
    gMultiSioArea->nextSendBuf = &gMultiSioArea->sendBuf[0];
    gMultiSioArea->currentSendBuf = &gMultiSioArea->sendBuf[1];
    gMultiSioArea->currentRecvBuf = gMultiSioArea->recvBuf[MULTI_SIO_RECV_BUF_CURRENT];
    gMultiSioArea->lastRecvBuf = gMultiSioArea->recvBuf[MULTI_SIO_RECV_BUF_LAST];
    gMultiSioArea->recvCheckBuf = gMultiSioArea->recvBuf[MULTI_SIO_RECV_BUF_CHECK];

    REG_IME = 0;
    REG_IE |= INTR_FLAG_SERIAL;
    REG_IME = 1;
}

/** Disable both link interrupts, idle the serial port, and clear the start flag. */
AT("00004758") void MultiSioStop(void)
{
    REG_IME = 0;
    REG_IE &= ~(INTR_FLAG_SERIAL | INTR_FLAG_TIMER3);
    REG_IME = 1;

    REG_SIOCNT = SIO_MULTI_MODE | SIO_115200_BPS;
    REG_TM3CNT = MULTI_SIO_TIMER_COUNT;
    REG_IF = INTR_FLAG_SERIAL | INTR_FLAG_TIMER3;

    gMultiSioArea->startFlag = FALSE;
}

/**
 * @brief Enable the interrupts this console's role needs.
 *
 * The parent drives exchanges from timer 3, so it masks the serial interrupt
 * and arms the timer; a child only listens for serial interrupts.
 */
AT("000047AC") void MultiSioStart(void)
{
    struct MultiSioArea *area = gMultiSioArea;

    if (area->type)
    {
        REG_IME = 0;
        REG_IE &= ~INTR_FLAG_SERIAL;
        REG_IE |= INTR_FLAG_TIMER3;
        REG_IME = 1;

        REG_SIOMULTICNT.ifEnable = 0;
        REG_TM3CNT = MULTI_SIO_TIMER_COUNT;
        REG_IF = INTR_FLAG_SERIAL | INTR_FLAG_TIMER3;

        REG_SIOCNT = SIO_MULTI_MODE;
        REG_SIOCNT |= SIO_INTR_ENABLE | SIO_115200_BPS;
        area->startFlag = TRUE;
    }
    else
    {
        REG_IME = 0;
        REG_IE |= INTR_FLAG_SERIAL;
        REG_IME = 1;
    }
}

/** Undo MultiSioStart() for this console's role and clear the start flag. */
AT("00004840") void MultiSioStopTransfer(void)
{
    if (gMultiSioArea->type)
    {
        REG_IME = 0;
        REG_IE &= ~(INTR_FLAG_SERIAL | INTR_FLAG_TIMER3);
        REG_IME = 1;

        REG_SIOCNT = SIO_MULTI_MODE | SIO_115200_BPS;
        REG_IF = INTR_FLAG_SERIAL | INTR_FLAG_TIMER3;
        REG_TM3CNT = MULTI_SIO_TIMER_COUNT;
    }
    else
    {
        REG_IME = 0;
        REG_IE &= ~INTR_FLAG_SERIAL;
        REG_IME = 1;
    }
    gMultiSioArea->startFlag = FALSE;
}

/**
 * @brief Run the once-a-frame connection state machine.
 *
 * While detecting, the console that sees SD high, SI low, and no transfer in
 * progress becomes the parent. After a player has connected for eight frames
 * the library starts validating received packets.
 *
 * @param recv Receives MULTI_SIO_BLOCK_SIZE bytes per player.
 * @return The status word (see MULTI_SIO_* status bits).
 */
AT("000048C0") u32 MultiSioMain(void *recv)
{
    struct SioMultiCnt sioCnt = REG_SIOMULTICNT;
    struct MultiSioArea *area = gMultiSioArea;

    switch (area->state)
    {
    case MULTI_SIO_STATE_DETECT:
        if (area->recvBufCounter == MULTI_SIO_COUNTER_IDLE)
        {
            if (sioCnt.sd != 1 || sioCnt.enable != 0)
                break;
            if (sioCnt.si == 0)
            {
                REG_IME = 0;
                REG_IE &= ~INTR_FLAG_SERIAL;
                REG_IE |= INTR_FLAG_TIMER3;
                REG_IME = 1;

                REG_SIOMULTICNT.ifEnable = 0;
                REG_TM3CNT = MULTI_SIO_TIMER_COUNT;
                REG_IF = INTR_FLAG_SERIAL | INTR_FLAG_TIMER3;
                area->type = MULTI_SIO_TYPE_PARENT;
            }
        }
        gMultiSioArea->state = MULTI_SIO_STATE_SYNC;
        // fallthrough
    case MULTI_SIO_STATE_SYNC:
        if (gMultiSioArea->connectedFlags)
        {
            if (gMultiSioArea->syncCounter < MULTI_SIO_SYNC_FRAMES)
                gMultiSioArea->syncCounter++;
            else
                gMultiSioArea->state = MULTI_SIO_STATE_RUNNING;
        }
        // fallthrough
    case MULTI_SIO_STATE_RUNNING:
        MultiSioRecvDataCheck(recv);
        break;
    }

    gMultiSioArea->frameCounter++;
    gMultiSioArea->status =
        (gMultiSioArea->type == MULTI_SIO_TYPE_PARENT ? MULTI_SIO_PARENT : 0)
        | gMultiSioArea->recvSuccessFlags
        | (gMultiSioArea->connectedFlags << MULTI_SIO_CONNECTED_ID_SHIFT)
        | (gMultiSioArea->hardError ? MULTI_SIO_HARD_ERROR : 0)
        | (sioCnt.id >= MULTI_SIO_PLAYERS_MAX ? MULTI_SIO_ID_OVER_ERROR : 0)
        | ((gMultiSioArea->syncCounter / MULTI_SIO_SYNC_FRAMES) << MULTI_SIO_SYNC_DONE_SHIFT);
    return gMultiSioArea->status;
}

/**
 * @brief Queue one block of game data as the next outgoing packet.
 * @param send MULTI_SIO_BLOCK_SIZE bytes to transmit.
 */
AT("000049F4") void MultiSioSendDataSet(const void *send)
{
    s32 sum = 0;
    u32 i;

    gMultiSioArea->nextSendBuf->frameCounter = gMultiSioArea->frameCounter;
    gMultiSioArea->nextSendBuf->recvErrorFlags =
        gMultiSioArea->connectedFlags ^ gMultiSioArea->recvSuccessFlags;
    gMultiSioArea->nextSendBuf->checksum = 0;
    CpuSet(send, gMultiSioArea->nextSendBuf->data, CPU_SET_32BIT | MULTI_SIO_BLOCK_WORDS);

    for (i = 0; i < MULTI_SIO_PACKET_HALFWORDS; i++)
        sum += ((u16 *)gMultiSioArea->nextSendBuf)[i];
    gMultiSioArea->nextSendBuf->checksum = ~sum - MULTI_SIO_CHECKSUM_BIAS;

    gMultiSioArea->sendBufFull = TRUE;
}

/**
 * @brief Validate the last completed exchange and copy out good packets.
 *
 * The completed receive buffer is rotated into recvCheckBuf with interrupts
 * masked. Each player's packet is copied to @p recv only when its checksum
 * passes; its data is cleared afterwards either way.
 *
 * @param recv Receives MULTI_SIO_BLOCK_SIZE bytes per player.
 * @return The players whose packets passed.
 */
AT("00004A4C") u32 MultiSioRecvDataCheck(void *recv)
{
    struct MultiSioPacket *packet;
    u8 recvComplete;
    s32 i;

    REG_IME = 0;
    packet = gMultiSioArea->recvCheckBuf;
    gMultiSioArea->recvCheckBuf = gMultiSioArea->lastRecvBuf;
    gMultiSioArea->lastRecvBuf = packet;
    recvComplete = gMultiSioArea->recvComplete;
    gMultiSioArea->recvComplete = FALSE;
    REG_IME = 1;

    gMultiSioArea->recvSuccessFlags = 0;
    if (recvComplete)
    {
        for (i = 0; i < MULTI_SIO_PLAYERS_MAX; i++)
        {
            s32 sum;
            u32 j;
            vu32 zero;

            packet = &gMultiSioArea->recvCheckBuf[i];
            for (sum = 0, j = 0; j < MULTI_SIO_PACKET_HALFWORDS; j++)
                sum += ((u16 *)packet)[j];

            if ((s16)sum == MULTI_SIO_CHECKSUM_RESULT)
            {
                CpuSet(packet->data, (u8 *)recv + i * MULTI_SIO_BLOCK_SIZE,
                       CPU_SET_32BIT | MULTI_SIO_BLOCK_WORDS);
                gMultiSioArea->recvSuccessFlags |= 1 << i;
            }

            zero = 0;
            CpuSet((void *)&zero, packet->data,
                   CPU_SET_SRC_FIXED | CPU_SET_32BIT | MULTI_SIO_BLOCK_WORDS);
        }
    }

    gMultiSioArea->connectedFlags |= gMultiSioArea->recvSuccessFlags;
    return gMultiSioArea->recvSuccessFlags;
}

/**
 * @brief Start this frame's exchange.
 *
 * The parent swaps in the queued packet and starts the transfer and timer once
 * a packet is ready. A child cannot start a transfer; if no serial interrupt has
 * arrived for MULTI_SIO_SLAVE_WAIT_MAX frames it wakes a pending IntrWait().
 */
AT("00004B08") void MultiSioBeginFrame(void)
{
    struct MultiSioPacket *swap;

    if (gMultiSioArea == NULL)
        return;

    if (gMultiSioArea->type)
    {
        if (gMultiSioArea->sendBufFull && gMultiSioArea->state && gMultiSioArea->startFlag)
        {
            gMultiSioArea->recvBufCounter = MULTI_SIO_RECV_IDLE;
            swap = gMultiSioArea->lastRecvBuf;
            gMultiSioArea->lastRecvBuf = gMultiSioArea->currentRecvBuf;
            gMultiSioArea->currentRecvBuf = swap;
            swap = gMultiSioArea->currentSendBuf;
            gMultiSioArea->currentSendBuf = gMultiSioArea->nextSendBuf;
            gMultiSioArea->nextSendBuf = swap;
            gMultiSioArea->sendBufFull = FALSE;
            gMultiSioArea->sendBufCounter = 0;

            gMultiSioArea->hardError = REG_SIOMULTICNT.error;
            REG_SIOMULTICNT.data = MULTI_SIO_SYNC_DATA;
            REG_SIOCNT |= SIO_START;
            REG_TM3CNT_H = TIMER_ENABLE | TIMER_INTR_ENABLE;
        }
    }
    else
    {
        if (gMultiSioArea->slaveWaitCounter < MULTI_SIO_SLAVE_WAIT_MAX)
        {
            gMultiSioArea->slaveWaitCounter++;
        }
        else
        {
            REG_IME = 0;
            INTR_CHECK |= INTR_FLAG_SERIAL;
            REG_IME = 1;
        }
    }
}

/**
 * @brief Serial interrupt: store one received halfword per player and send
 * the next.
 *
 * Receiving MULTI_SIO_SYNC_DATA after a completed exchange starts a new one:
 * the receive buffers rotate and a queued send packet becomes current.
 */
AT("00004BA4") void MultiSioIntr(void)
{
    u16 recvData[SIO_MULTI_REGISTER_COUNT];
    struct MultiSioPacket *swap;
    s32 i;

    // The four SIOMULTI registers are read as one 64-bit unit.
    *(u64 *)recvData = *(u64 *)REG_ADDR_SIOMULTI0;
    gMultiSioArea->hardError = REG_SIOMULTICNT.error;

    if (recvData[0] == MULTI_SIO_SYNC_DATA
     && gMultiSioArea->recvBufCounter > MULTI_SIO_PACKET_HALFWORDS - 1)
    {
        gMultiSioArea->recvBufCounter = MULTI_SIO_RECV_IDLE;
        swap = gMultiSioArea->lastRecvBuf;
        gMultiSioArea->lastRecvBuf = gMultiSioArea->currentRecvBuf;
        gMultiSioArea->currentRecvBuf = swap;
        if (gMultiSioArea->sendBufFull)
        {
            swap = gMultiSioArea->currentSendBuf;
            gMultiSioArea->currentSendBuf = gMultiSioArea->nextSendBuf;
            gMultiSioArea->nextSendBuf = swap;
            gMultiSioArea->sendBufFull = FALSE;
            gMultiSioArea->sendBufCounter = 0;
        }
        REG_IME = 0;
        INTR_CHECK |= INTR_FLAG_SERIAL;
        REG_IME = 1;
    }

    if (gMultiSioArea->sendBufCounter < MULTI_SIO_PACKET_HALFWORDS)
        REG_SIOMULTICNT.data =
            ((u16 *)gMultiSioArea->currentSendBuf)[gMultiSioArea->sendBufCounter];
    if (gMultiSioArea->sendBufCounter < MULTI_SIO_COUNTER_IDLE)
        gMultiSioArea->sendBufCounter++;

    if (gMultiSioArea->recvBufCounter >= 0)
    {
        for (i = 0; i < MULTI_SIO_PLAYERS_MAX; i++)
            ((u16 *)&gMultiSioArea->currentRecvBuf[i])[gMultiSioArea->recvBufCounter] =
                recvData[i];
        if (gMultiSioArea->recvBufCounter == MULTI_SIO_PACKET_HALFWORDS - 1)
            gMultiSioArea->recvComplete = TRUE;
    }
    if (gMultiSioArea->recvBufCounter < MULTI_SIO_PACKET_HALFWORDS)
        gMultiSioArea->recvBufCounter++;

    if (gMultiSioArea->type)
        REG_TM3CNT_H = 0;
    if (gMultiSioArea->sendBufCounter < MULTI_SIO_COUNTER_IDLE && gMultiSioArea->type)
    {
        REG_SIOCNT |= SIO_START;
        REG_TM3CNT_H = TIMER_ENABLE | TIMER_INTR_ENABLE;
    }
    gMultiSioArea->slaveWaitCounter = 0;
}

/** @return Nonzero when the last exchange saw a serial error. */
AT("00004D74") u32 MultiSioGetHardError(void)
{
    return gMultiSioArea->hardError;
}

/** Forget the last exchange's serial error. */
AT("00004D80") void MultiSioClearHardError(void)
{
    gMultiSioArea->hardError = FALSE;
}
