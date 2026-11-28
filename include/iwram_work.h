#ifndef IWRAM_WORK_H
#define IWRAM_WORK_H

#include "gba/types.h"

/*
 * The work area at IWRAM 0x03000810 (gIwramField0810). The dialogue
 * configuration sits at its start, its buffer table at +0x2050 (see
 * InitBufferTable2050()), and the HBlank DMA raster state at +0x2060
 * (absolute 0x03002870, also reached by the Iwram*Field2870 accessors).
 */
struct DialogueRuntimeConfig
{
    u16 flags;
    u16 tileBase;
    u16 tileLimit;
    u16 mapBase;
    u16 mapLimit;
    u8 unknown0A[18];
    u16 activeWindow;
};

/* Double-buffered HBlank DMA0 source for per-scanline effects. */
struct RasterDma
{
    u8 enabled;
    u8 buffer;              /* index into sources */
    u8 unknown02[2];
    u32 count;              /* bytes per transfer */
    u32 sources[2];
    u32 destination;        /* I/O register written each scanline */
};

#define IWRAM_WORK_RASTER_OFFSET 0x2060

struct IwramWork0810
{
    struct DialogueRuntimeConfig dialogue;
    u8 unknown0020[IWRAM_WORK_RASTER_OFFSET - sizeof(struct DialogueRuntimeConfig)];
    struct RasterDma raster;
};

extern struct IwramWork0810 gIwramField0810;

void RasterDmaUpdate(s32 swap);

#endif /* IWRAM_WORK_H */
