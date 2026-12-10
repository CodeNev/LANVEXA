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

/* HHDM = Higher Half Direct Map. Gives us the virtual base address that
 * maps to physical address 0. Required to access physical memory
 * (VGA text buffer at 0xB8000, MMIO, etc.) from a higher-half kernel. */
__attribute__((used, section(".limine_requests")))
static volatile struct limine_hhdm_request hhdm_request = {
    .id = LIMINE_HHDM_REQUEST_ID,
    .revision = 0
};

static void hcf(void) {
    for (;;) __asm__ volatile ("hlt");
}

/* ---- Kernel entry point -------------------------------------------- */

void kmain(void) {
    __asm__ volatile ("cli");

    serial_init();
    serial_print("[PsyNel] Kernel entry\n");

    idt_init();
    serial_print("[PsyNel] IDT loaded (256 gates)\n");

    pic_remap();
    serial_print("[PsyNel] PIC remapped, all IRQs masked\n");

    keyboard_init();
    serial_print("[PsyNel] Keyboard IRQ1 enabled\n");

    /* Fetch HHDM offset from Limine. */
    uint64_t hhdm = 0;
    if (hhdm_request.response != NULL) {
        hhdm = hhdm_request.response->offset;
        serial_print("[PsyNel] HHDM offset acquired\n");
    } else {
        serial_print("[PsyNel] WARNING: HHDM response NULL\n");
    }

    shell_set_hhdm(hhdm);
    serial_print("[PsyNel] Shell initialized\n");

    __asm__ volatile ("sti");
    serial_print("[PsyNel] Interrupts on, entering shell\n");

    shell_run();

    serial_print("[PsyNel] shell returned unexpectedly\n");
    hcf();
}
