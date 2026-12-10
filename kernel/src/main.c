#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <limine.h>
#include "idt.h"
#include "pic.h"
#include "keyboard.h"
#include "shell.h"

__attribute__((used, section(".limine_requests")))
static volatile uint64_t limine_base_revision[] = LIMINE_BASE_REVISION(3);

__attribute__((used, section(".limine_requests")))
static volatile struct limine_framebuffer_request framebuffer_request = {
    .id = LIMINE_FRAMEBUFFER_REQUEST_ID,
    .revision = 0
};

static void hcf(void) { for (;;) __asm__ volatile ("hlt"); }

void kmain(void) {
    idt_init();
    pic_remap();
    keyboard_init();
    __asm__ volatile ("sti");
    shell_run();
    hcf();
}
