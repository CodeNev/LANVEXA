#include "keyboard.h"
#include "io.h"
#include "idt.h"
#include "pic.h"

#define KBD_BUFFER_SIZE 256
static char kbd_buffer[KBD_BUFFER_SIZE];
static volatile int kbd_head = 0, kbd_tail = 0;

extern void keyboard_irq_stub(void); // از فایل اسمبلی

static const char keymap[128] = {
    [0x02]='1',[0x03]='2',[0x04]='3',[0x05]='4',[0x06]='5',
    [0x07]='6',[0x08]='7',[0x09]='8',[0x0A]='9',[0x0B]='0',
    [0x0C]='-',[0x0D]='=',
    [0x10]='q',[0x11]='w',[0x12]='e',[0x13]='r',[0x14]='t',
    [0x15]='y',[0x16]='u',[0x17]='i',[0x18]='o',[0x19]='p',
    [0x1A]='[',[0x1B]=']',
    [0x1E]='a',[0x1F]='s',[0x20]='d',[0x21]='f',[0x22]='g',
    [0x23]='h',[0x24]='j',[0x25]='k',[0x26]='l',
    [0x27]=';',[0x28]='\'',
    [0x2C]='z',[0x2D]='x',[0x2E]='c',[0x2F]='v',[0x30]='b',
    [0x31]='n',[0x32]='m',
    [0x33]=',',[0x34]='.',[0x35]='/',
    [0x39]=' ',
    [0x1C]='\n',
    [0x0E]='\b',
};

static void kbd_push(char c) {
    int next = (kbd_head + 1) % KBD_BUFFER_SIZE;
    if (next != kbd_tail) {
        kbd_buffer[kbd_head] = c;
        kbd_head = next;
    }
}

/* این تابع از پوستهٔ اسمبلی فراخوانی می‌شود */
void keyboard_irq_handler_c(void) {
    uint8_t scancode = inb(0x60);
    if (!(scancode & 0x80)) { // فقط کلیدهای فشرده‌شده
        char c = keymap[scancode];
        if (c) kbd_push(c);
    }
    outb(0x20, 0x20); // EOI
}

void keyboard_init(void) {
    idt_set_gate(0x21, (uint64_t)keyboard_irq_stub, 0x08, 0x8E);
    pic_unmask_irq(1);
}

int keyboard_has_char(void) {
    return kbd_head != kbd_tail;
}

char keyboard_getchar(void) {
    while (!keyboard_has_char()) {
        __asm__ volatile ("hlt");
    }
    char c = kbd_buffer[kbd_tail];
    kbd_tail = (kbd_tail + 1) % KBD_BUFFER_SIZE;
    return c;
}