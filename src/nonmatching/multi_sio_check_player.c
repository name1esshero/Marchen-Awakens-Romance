/*
 * Nonmatching reconstruction of MultiSioCheckPlayer (0x08004CDC, 152 bytes).
 * agbcc produces the same size and instructions except that it cross-jumps
 * the "stored flag behind" path's `return MULTI_SIO_PLAYER_OK` into the shared
 * exit, where the ROM keeps its own `movs r0, #1; b`. See "MultiSio player
 * watchdog" in docs/decompilation-notes.md for the forms tested.
 */
#include "multi_sio.h"

/**
 * @brief Track how long a player's packets have been missing.
 *
 * The +0x134 counter grows on each frame without a valid packet from the
 * player and resets when one arrives.
 *
 * @param player Player number.
 * @return MULTI_SIO_PLAYER_TIMED_OUT once MULTI_SIO_TIMEOUT_FRAMES frames have
 * passed without a packet, otherwise MULTI_SIO_PLAYER_OK (the
 * MULTI_SIO_PLAYER_LOST path rechecks the flag just tested and is unreachable
 * unless the area changes underneath it).
 */
u32 MultiSioCheckPlayer(u32 player)
{
    struct MultiSioArea *area = gMultiSioArea;
    u8 flags = area->recvSuccessFlags;
    u32 received = (flags >> player) & 1;

    if (received == 0)
    {
        if (area->lastRecvFlag[player] >= ((1u << player) & flags))
        {
            if (++area->missedFrames[player] > MULTI_SIO_TIMEOUT_FRAMES)
            {
                area->missedFrames[player] = received;
                area->lastRecvFlag[player] = 0;
                return MULTI_SIO_PLAYER_TIMED_OUT;
            }
        }
        else
        {
            area->missedFrames[player] = received;
            area->lastRecvFlag[player] = (1u << player) & flags;
            return MULTI_SIO_PLAYER_OK;
        }
    }
    else
    {
        area->missedFrames[player] = 0;
        area->lastRecvFlag[player] = 0;
        if (((gMultiSioArea->recvSuccessFlags >> player) & 1) == 0)
            return MULTI_SIO_PLAYER_LOST;
    }
    return MULTI_SIO_PLAYER_OK;
}
