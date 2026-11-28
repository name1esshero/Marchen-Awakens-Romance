#ifndef INTERRUPT_H
#define INTERRUPT_H

#include "gba/types.h"

typedef void (*IntrFunc)(void);

/* Slots of the interrupt handler table. Its initial contents are the ROM
 * table at 0x080869E0; gIwramBase + 0x808 holds the pointer to the copy that
 * SoundSetIrqMode() patches. */
#define INTR_SLOT_SERIAL 0
#define INTR_SLOT_VBLANK 1
#define INTR_SLOT_SOUND  2

void IntrDummy(void);
void IntrDummySlot3(void);
void IntrDummySlot4(void);
void VBlankIntr(void);
void SerialIntr(void);

#endif /* INTERRUPT_H */
