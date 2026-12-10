#ifndef PIC_H
#define PIC_H

#include <stdint.h>

#define PIC1_CMD  0x20
#define PIC1_DATA 0x21
#define PIC2_CMD  0xA0
#define PIC2_DATA 0xA1

/* Remap PIC IRQs to 0x20..0x2F and mask ALL IRQs. */
void pic_remap(void);

/* Mask every IRQ on both PICs. */
void pic_mask_all(void);

/* Unmask a single IRQ (0..15). Handles the master->slave cascade. */
void pic_unmask_irq(uint8_t irq);

/* Send End-Of-Interrupt for the given IRQ. */
void pic_send_eoi(uint8_t irq);

#endif
