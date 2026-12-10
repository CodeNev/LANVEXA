#include "shell.h"
#include "keyboard.h"
#include "io.h"
#include <stdint.h>

#define VGA_WIDTH  80
#define VGA_HEIGHT 25

/* The kernel is linked at higher half, so the physical address 0xB8000
 * is NOT mapped at virtual 0xB8000. We must use hhdm_offset + 0xB8000. */
static volatile uint16_t *vga = NULL;
static int vga_pos = 0;

void shell_set_hhdm(uint64_t hhdm_offset) {
    vga = (volatile uint16_t *)(hhdm_offset + 0xB8000);
}

static void vga_clear_row(int row) {
    for (int i = 0; i < VGA_WIDTH; i++)
        vga[row * VGA_WIDTH + i] = 0x0F20;
}

static void vga_scroll(void) {
    for (int i = 0; i < (VGA_HEIGHT - 1) * VGA_WIDTH; i++)
        vga[i] = vga[i + VGA_WIDTH];
    vga_clear_row(VGA_HEIGHT - 1);
    vga_pos = (VGA_HEIGHT - 1) * VGA_WIDTH;
}

static void vga_putchar(char c) {
    if (vga == NULL) return;
    if (c == '\n') {
        vga_pos += VGA_WIDTH - (vga_pos % VGA_WIDTH);
    } else if (c == '\b') {
        if (vga_pos > 0) {
            vga_pos--;
            vga[vga_pos] = 0x0F20;
        }
    } else if (c == '\t') {
        int next = (vga_pos + 4) & ~3;
        while (vga_pos < next && vga_pos < VGA_WIDTH * VGA_HEIGHT)
            vga[vga_pos++] = 0x0F20;
    } else {
        vga[vga_pos++] = (uint16_t)((0x0F << 8) | (uint8_t)c);
    }
    if (vga_pos >= VGA_WIDTH * VGA_HEIGHT)
        vga_scroll();
}

static void vga_print(const char *s) {
    while (*s) vga_putchar(*s++);
}

static int str_cmp(const char *a, const char *b) {
    while (*a && *b && *a == *b) { a++; b++; }
    return (int)(uint8_t)*a - (int)(uint8_t)*b;
}

static void str_trim(char *s) {
    char *start = s;
    while (*start == ' ' || *start == '\t') start++;
    if (start != s) {
        char *d = s;
        while (*start) *d++ = *start++;
        *d = '\0';
    }
    int len = 0;
    while (s[len]) len++;
    while (len > 0 && (s[len - 1] == ' ' || s[len - 1] == '\t'))
        s[--len] = '\0';
}

static void read_line(char *buf, int max) {
    int i = 0;
    for (;;) {
        char c = keyboard_getchar();
        if (c == '\n' || c == '\r') {
            vga_putchar('\n');
            buf[i] = '\0';
            return;
        } else if (c == '\b') {
            if (i > 0) { i--; vga_putchar('\b'); }
        } else if (c == '\t') {
            if (i < max - 1) { buf[i++] = ' '; vga_putchar(' '); }
        } else if (c >= 32 && c < 127) {
            if (i < max - 1) { buf[i++] = c; vga_putchar(c); }
        }
    }
}

static void cmd_help(void) {
    vga_print("PsyNel Shell - Commands\n");
    vga_print("  help    Show this message\n");
    vga_print("  echo    Print text\n");
    vga_print("  clear   Clear the screen\n");
    vga_print("  reboot  Restart the system\n");
}

static void cmd_clear(void) {
    if (vga == NULL) return;
    for (int i = 0; i < VGA_WIDTH * VGA_HEIGHT; i++)
        vga[i] = 0x0F20;
    vga_pos = 0;
}

static void cmd_reboot(void) {
    for (int i = 0; i < 1000; i++) {
        if (!(inb(0x64) & 0x02)) break;
        io_wait();
    }
    outb(0x64, 0xFE);
    for (;;) __asm__ volatile ("hlt");
}

void shell_run(void) {
    char line[256];

    cmd_clear();
    vga_print("PsyNel OS v0.1\n");
    vga_print("Type 'help' for commands.\n\n");

    for (;;) {
        vga_print("PsyNel> ");
        read_line(line, sizeof(line));
        str_trim(line);

        if (line[0] == '\0') continue;

        char *cmd  = line;
        char *args = line;
        while (*args && *args != ' ') args++;
        if (*args == ' ') {
            *args++ = '\0';
            while (*args == ' ') args++;
        }

        if      (str_cmp(cmd, "help")   == 0) cmd_help();
        else if (str_cmp(cmd, "echo")   == 0) { vga_print(args); vga_putchar('\n'); }
        else if (str_cmp(cmd, "clear")  == 0) cmd_clear();
        else if (str_cmp(cmd, "reboot") == 0) cmd_reboot();
        else {
            vga_print("Unknown command: ");
            vga_print(cmd);
            vga_putchar('\n');
        }
    }
}
