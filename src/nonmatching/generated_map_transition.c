/*
 * Nonmatching reconstruction of sub_08071538 (0x08071538, 692 bytes).
 * agbcc emits 656 bytes: it keeps X in ip and the connection index in r6,
 * rather than X/Y in r7/r6 and the index in ip, and removes the repeated
 * zero-index assignment. The resulting shorter range branches also change
 * the literal pools. See "Generated-room transitions" in
 * docs/decompilation-notes.md for the source forms tested.
 */
#include "map_generation.h"
#include "kmp.h"

/**
 * @brief Prepare a generated-room exit and advance to its connected cell.
 * @param map Generated field whose current cell and pending destination change.
 * @param x Actor X coordinate in signed 16.16 pixels.
 * @param y Actor Y coordinate in signed 16.16 pixels.
 * @param attribute One of GENERATED_MAP_EXIT_*; other attributes fail unchanged.
 * @return TRUE when the current cell has the requested connection, else FALSE.
 * Valid room bands and corridor exits write the pending destination before
 * testing connectivity. A failed connection therefore leaves those writes.
 */
u32 GeneratedMapTryTransition(struct GeneratedFieldMap *map, s32 x, s32 y,
                              u16 attribute)
{
    u32 tileX = x >> GENERATED_MAP_FIXED_TILE_SHIFT;
    u32 tileY = y >> GENERATED_MAP_FIXED_TILE_SHIFT;
    /* Clockwise connection slots: north 0..3, east 4..7,
     * south 11..8, west 15..12 as the coordinate increases. */
    u32 connection = 0;
    s32 step;
    u32 record;

    switch (attribute)
    {
    case GENERATED_MAP_EXIT_NORTH:
        if (map->cellRecords[map->currentCell] & GENERATED_MAP_CELL_ROOM)
        {
            if (tileX < GENERATED_MAP_EXIT_BAND_TILES)
                connection = GENERATED_MAP_NORTH_CONNECTION_FIRST;
            else if (tileX - GENERATED_MAP_EXIT_BAND_TILES < GENERATED_MAP_EXIT_BAND_TILES)
                connection = GENERATED_MAP_NORTH_CONNECTION_FIRST + 1;
            else if (tileX - 2 * GENERATED_MAP_EXIT_BAND_TILES < GENERATED_MAP_EXIT_BAND_TILES)
                connection = GENERATED_MAP_NORTH_CONNECTION_FIRST + 2;
            else if (tileX - 3 * GENERATED_MAP_EXIT_BAND_TILES < GENERATED_MAP_EXIT_BAND_TILES)
                connection = GENERATED_MAP_NORTH_CONNECTION_FIRST + 3;
            else
                return FALSE;
            map->transitionX = x;
            map->transitionY = (GENERATED_MAP_ROOM_NORTH_Y_ORIGIN << KMP_FIXED_SHIFT) - y;
        }
        else
        {
            map->transitionX = x;
            map->transitionY = (GENERATED_MAP_CORRIDOR_NORTH_Y_ORIGIN << KMP_FIXED_SHIFT) - y;
        }
        step = -map->width;
        map->transitionDirection = GENERATED_MAP_TRANSITION_NORTH;
        break;
    case GENERATED_MAP_EXIT_SOUTH:
        if (map->cellRecords[map->currentCell] & GENERATED_MAP_CELL_ROOM)
        {
            if (tileX < GENERATED_MAP_EXIT_BAND_TILES)
                connection = GENERATED_MAP_SOUTH_CONNECTION_FIRST;
            else if (tileX - GENERATED_MAP_EXIT_BAND_TILES < GENERATED_MAP_EXIT_BAND_TILES)
                connection = GENERATED_MAP_SOUTH_CONNECTION_FIRST - 1;
            else if (tileX - 2 * GENERATED_MAP_EXIT_BAND_TILES < GENERATED_MAP_EXIT_BAND_TILES)
                connection = GENERATED_MAP_SOUTH_CONNECTION_FIRST - 2;
            else if (tileX - 3 * GENERATED_MAP_EXIT_BAND_TILES < GENERATED_MAP_EXIT_BAND_TILES)
                connection = GENERATED_MAP_SOUTH_CONNECTION_FIRST - 3;
            else
                return FALSE;
            map->transitionX = x;
            map->transitionY = GENERATED_MAP_ROOM_ENTRY_MIN << KMP_FIXED_SHIFT;
        }
        else
        {
            map->transitionX = x;
            map->transitionY = GENERATED_MAP_CORRIDOR_ENTRY_MIN << KMP_FIXED_SHIFT;
        }
        step = map->width;
        map->transitionDirection = GENERATED_MAP_TRANSITION_SOUTH;
        break;
    case GENERATED_MAP_EXIT_EAST:
        if (map->cellRecords[map->currentCell] & GENERATED_MAP_CELL_ROOM)
        {
            if (tileY < GENERATED_MAP_EXIT_BAND_TILES)
                connection = GENERATED_MAP_EAST_CONNECTION_FIRST;
            else if (tileY - GENERATED_MAP_EXIT_BAND_TILES < GENERATED_MAP_EXIT_BAND_TILES)
                connection = GENERATED_MAP_EAST_CONNECTION_FIRST + 1;
            else if (tileY - 2 * GENERATED_MAP_EXIT_BAND_TILES < GENERATED_MAP_EXIT_BAND_TILES)
                connection = GENERATED_MAP_EAST_CONNECTION_FIRST + 2;
            else if (tileY - 3 * GENERATED_MAP_EXIT_BAND_TILES < GENERATED_MAP_EXIT_BAND_TILES)
                connection = GENERATED_MAP_EAST_CONNECTION_FIRST + 3;
            else
                return FALSE;
            map->transitionX = GENERATED_MAP_ROOM_ENTRY_MIN << KMP_FIXED_SHIFT;
            map->transitionY = y;
        }
        else
        {
            map->transitionX = GENERATED_MAP_CORRIDOR_ENTRY_MIN << KMP_FIXED_SHIFT;
            map->transitionY = y;
        }
        step = 1;
        map->transitionDirection = GENERATED_MAP_TRANSITION_EAST;
        break;
    case GENERATED_MAP_EXIT_WEST:
        if (map->cellRecords[map->currentCell] & GENERATED_MAP_CELL_ROOM)
        {
            if (tileY < GENERATED_MAP_EXIT_BAND_TILES)
                connection = GENERATED_MAP_WEST_CONNECTION_FIRST;
            else if (tileY - GENERATED_MAP_EXIT_BAND_TILES < GENERATED_MAP_EXIT_BAND_TILES)
                connection = GENERATED_MAP_WEST_CONNECTION_FIRST - 1;
            else if (tileY - 2 * GENERATED_MAP_EXIT_BAND_TILES < GENERATED_MAP_EXIT_BAND_TILES)
                connection = GENERATED_MAP_WEST_CONNECTION_FIRST - 2;
            else if (tileY - 3 * GENERATED_MAP_EXIT_BAND_TILES < GENERATED_MAP_EXIT_BAND_TILES)
                connection = GENERATED_MAP_WEST_CONNECTION_FIRST - 3;
            else
                return FALSE;
            map->transitionX = GENERATED_MAP_ROOM_WEST_ENTRY_X << KMP_FIXED_SHIFT;
            map->transitionY = y;
        }
        else
        {
            map->transitionX = GENERATED_MAP_CORRIDOR_WEST_ENTRY_X << KMP_FIXED_SHIFT;
            map->transitionY = y;
        }
        step = -1;
        map->transitionDirection = GENERATED_MAP_TRANSITION_WEST;
        break;
    default:
        return FALSE;
    }
    {
        u32 current = map->currentCell;
        u32 mask;
        record = map->cellRecords[current];
        if (record & GENERATED_MAP_CELL_ROOM)
            mask = GENERATED_MAP_CONNECTION_BIT << connection;
        else
            mask = GENERATED_MAP_CELL_CORRIDOR;
        if (record & mask)
        {
            map->currentCell = current + step;
            return TRUE;
        }
    }
    return FALSE;
}
