#include "keyboard.h"
#include "io.h"
#include "idt.h"
#include "pic.h"

#define KBD_BUFFER_SIZE 256

static char kbd_buffer[KBD_BUFFER_SIZE];
static volatile int kbd_head = 0;
static volatile int kbd_tail = 0;

static int shift_pressed = 0;
static int caps_lock     = 0;
static int extended      = 0;

/* Provided by isr_stubs.S */
extern void keyboard_irq_stub(void);

/* US layout, unshifted. */
static const char keymap_lower[128] = {
    [0x02]='1',[0x03]='2',[0x04]='3',[0x05]='4',[0x06]='5',
    [0x07]='6',[0x08]='7',[0x09]='8',[0x0A]='9',[0x0B]='0',
    [0x0C]='-',[0x0D]='=',
    [0x0E]='\b',[0x0F]='\t',
    [0x10]='q',[0x11]='w',[0x12]='e',[0x13]='r',[0x14]='t',
    [0x15]='y',[0x16]='u',[0x17]='i',[0x18]='o',[0x19]='p',
    [0x1A]='[',[0x1B]=']',
    [0x1C]='\n',
    [0x1E]='a',[0x1F]='s',[0x20]='d',[0x21]='f',[0x22]='g',
    [0x23]='h',[0x24]='j',[0x25]='k',[0x26]='l',
    [0x27]=';',[0x28]='\'',
    [0x29]='`',
    [0x2B]='\\',
    [0x2C]='z',[0x2D]='x',[0x2E]='c',[0x2F]='v',[0x30]='b',
    [0x31]='n',[0x32]='m',
    [0x33]=',',[0x34]='.',[0x35]='/',
    [0x39]=' ',
};

/* US layout, shifted. */
static const char keymap_upper[128] = {
    [0x02]='!',[0x03]='@',[0x04]='#',[0x05]='$',[0x06]='%',
    [0x07]='^',[0x08]='&',[0x09]='*',[0x0A]='(',[0x0B]=')',
    [0x0C]='_',[0x0D]='+',
    [0x0E]='\b',[0x0F]='\t',
    [0x10]='Q',[0x11]='W',[0x12]='E',[0x13]='R',[0x14]='T',
    [0x15]='Y',[0x16]='U',[0x17]='I',[0x18]='O',[0x19]='P',
    [0x1A]='{',[0x1B]='}',
    [0x1C]='\n',
    [0x1E]='A',[0x1F]='S',[0x20]='D',[0x21]='F',[0x22]='G',
    [0x23]='H',[0x24]='J',[0x25]='K',[0x26]='L',
    [0x27]=':',[0x28]='"',
    [0x29]='~',
    [0x2B]='|',
    [0x2C]='Z',[0x2D]='X',[0x2E]='C',[0x2F]='V',[0x30]='B',
    [0x31]='N',[0x32]='M',
    [0x33]='<',[0x34]='>',[0x35]='?',
    [0x39]=' ',
};

static void kbd_push(char c) {
    int next = (kbd_head + 1) % KBD_BUFFER_SIZE;
    if (next != kbd_tail) {
        kbd_buffer[kbd_head] = c;
        kbd_head = next;
    }
    /* If full, drop the newest character silently. */
}

/* Called from keyboard_irq_stub (assembly). */
void keyboard_irq_handler_c(void) {
    uint8_t scancode = inb(0x60);
    int released = scancode & 0x80;
    uint8_t code = scancode & 0x7F;

    if (scancode == 0xE0) {
        extended = 1;
    } else if (extended) {
        /* Extended key (arrows, etc.) - ignored for now. */
        extended = 0;
    } else {
        if (code == 0x2A || code == 0x36) {       /* Shift left / right */
            shift_pressed = !released;
        } else if (code == 0x3A && !released) {   /* Caps Lock */
            caps_lock = !caps_lock;
        } else if (!released) {
            char lower = keymap_lower[code];
            int is_letter = (lower >= 'a' && lower <= 'z');
            int use_upper = is_letter
                          ? (shift_pressed ^ caps_lock)
                          : shift_pressed;
            char c = use_upper ? keymap_upper[code] : lower;
            if (c) kbd_push(c);
        }
    }

    pic_send_eoi(1);
}

void keyboard_init(void) {
    idt_set_gate(0x21, (uint64_t)keyboard_irq_stub, 0x08, 0x8E);
    pic_unmask_irq(1);
}

int keyboard_has_char(void) {
    return kbd_head != kbd_tail;
}

char keyboard_getchar(void) {
    /* Atomic "wait for interrupt" pattern: STI takes effect only after
     * HLT, so no interrupt can be lost between the check and the halt. */
    while (kbd_head == kbd_tail) {
        __asm__ volatile ("sti; hlt");
    }
    char c = kbd_buffer[kbd_tail];
    kbd_tail = (kbd_tail + 1) % KBD_BUFFER_SIZE;
    return c;
}
