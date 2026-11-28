/* Small integer geometry helpers shared by field, battle, and sprite code. */
#include "geometry.h"

#include "gba/bios.h"
#include "gba/io_reg.h"
#include "rom_section.h"

/** Return the integer Euclidean distance between two signed 16-bit points. */
AT("000020EC")
u16 CalculatePointDistance(s16 firstX, s16 firstY, s16 secondX, s16 secondY)
{
    s32 x1 = firstX;
    s32 y1 = firstY;
    s32 x2 = secondX;
    s32 y2 = secondY;
    s32 deltaX;
    s32 deltaY;

    deltaX = x2 - x1;
    deltaY = y2 - y1;

    return Sqrt(deltaX * deltaX + deltaY * deltaY);
}

/** Return the BIOS polar angle from the first point to the second. */
AT("00002118")
s16 CalculatePointAngle(s16 firstX, s16 firstY, s16 secondX, s16 secondY)
{
    s32 x1 = firstX;
    s32 y1 = firstY;
    s32 x2 = secondX;
    s32 y2 = secondY;
    return ArcTan2((s16)(x2 - x1), (s16)(y2 - y1));
}
AT("00002118") const u8 CalculatePointAngleTail[2] = {0, 0};

/**
 * @brief Test whether a centered rectangle lies entirely off the screen.
 * @param x Center X in screen pixels.
 * @param y Center Y in screen pixels.
 * @param halfWidth Half the rectangle's width.
 * @param halfHeight Half the rectangle's height.
 * @return -1 when no part of the rectangle is visible, otherwise 0.
 */
AT("000023D8")
s32 IsRectOffScreen(s32 x, s32 y, s32 halfWidth, s32 halfHeight)
{
    if (x + halfWidth < 0 || x - halfWidth > DISPLAY_WIDTH
     || y + halfHeight < 0 || y - halfHeight > DISPLAY_HEIGHT)
        return -1;
    return 0;
}
AT("000023D8") const u8 IsRectOffScreenTail[2] = {0, 0};
