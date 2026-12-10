#include "pic.h"
#include "io.h"

void pic_remap(void) {
    /* ICW1: start init sequence */
    outb(PIC1_CMD, 0x11); io_wait();
    outb(PIC2_CMD, 0x11); io_wait();

    /* ICW2: vector offsets. Master -> 0x20, Slave -> 0x28 */
    outb(PIC1_DATA, 0x20); io_wait();
    outb(PIC2_DATA, 0x28); io_wait();

    /* ICW3: cascade wiring */
    outb(PIC1_DATA, 0x04); io_wait();
    outb(PIC2_DATA, 0x02); io_wait();

    /* ICW4: 8086 mode */
    outb(PIC1_DATA, 0x01); io_wait();
    outb(PIC2_DATA, 0x01); io_wait();

    /* Mask ALL IRQs. Only specific drivers may unmask what they handle. */
    outb(PIC1_DATA, 0xFF);
    outb(PIC2_DATA, 0xFF);
}

void pic_mask_all(void) {
    outb(PIC1_DATA, 0xFF);
    outb(PIC2_DATA, 0xFF);
}

void pic_unmask_irq(uint8_t irq) {
    if (irq >= 16) return;   /* bounds check */

    uint16_t port;
    uint8_t  bit;

    if (irq < 8) {
        port = PIC1_DATA;
        bit  = irq;
    } else {
        port = PIC2_DATA;
        bit  = (uint8_t)(irq - 8);

        /* Cascade: slave IRQs only reach the CPU if IRQ2 on master is open. */
        uint8_t master_mask = inb(PIC1_DATA);
        master_mask &= (uint8_t)~(1u << 2);
        outb(PIC1_DATA, master_mask);
    }

    uint8_t mask = inb(port);
    mask &= (uint8_t)~(1u << bit);
    outb(port, mask);
}

void pic_send_eoi(uint8_t irq) {
    if (irq >= 8) outb(PIC2_CMD, 0x20);  /* slave EOI first */
    outb(PIC1_CMD, 0x20);
}
