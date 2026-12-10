#ifndef IDT_H
#define IDT_H

#include <stdint.h>

/* Initialize the Interrupt Descriptor Table (all entries -> default_stub). */
void idt_init(void);

/* Set a single IDT gate. flags: 0x8E = present, DPL=0, 64-bit interrupt gate. */
void idt_set_gate(uint8_t num, uint64_t base, uint16_t sel, uint8_t flags);

#endif
