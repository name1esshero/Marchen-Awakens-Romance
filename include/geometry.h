#ifndef GEOMETRY_H
#define GEOMETRY_H

#include "gba/types.h"

u16 CalculatePointDistance(s16 firstX, s16 firstY, s16 secondX, s16 secondY);
s16 CalculatePointAngle(s16 firstX, s16 firstY, s16 secondX, s16 secondY);
s32 IsRectOffScreen(s32 x, s32 y, s32 halfWidth, s32 halfHeight);

#endif /* GEOMETRY_H */
