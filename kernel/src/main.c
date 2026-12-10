#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <limine.h>
#include "idt.h"
#include "pic.h"
#include "keyboard.h"
#include "shell.h"
#include "serial.h"

/* ---- Limine requests ------------------------------------------------ */

__attribute__((used, section(".limine_requests")))
static volatile uint64_t limine_base_revision[] = LIMINE_BASE_REVISION(3);

__attribute__((used, section(".limine_requests")))
static volatile struct limine_framebuffer_request framebuffer_request = {
    .id = LIMINE_FRAMEBUFFER_REQUEST_ID,
    .revision = 0
};

static void hcf(void) {
    for (;;) __asm__ volatile ("hlt");
}

/* ---- Kernel entry point -------------------------------------------- */

void kmain(void) {
    /* Interrupts are off during setup (Limine leaves them masked too). */
    __asm__ volatile ("cli");

    serial_init();
    serial_print("[PsyNel] Kernel entry\n");

    idt_init();
    serial_print("[PsyNel] IDT loaded (256 gates)\n");

    pic_remap();
    serial_print("[PsyNel] PIC remapped, all IRQs masked\n");

    keyboard_init();
    serial_print("[PsyNel] Keyboard IRQ1 enabled\n");

    __asm__ volatile ("sti");
    serial_print("[PsyNel] Interrupts on, entering shell\n");

    shell_run();

    /* Not reached. */
    serial_print("[PsyNel] shell returned unexpectedly\n");
    hcf();
}
