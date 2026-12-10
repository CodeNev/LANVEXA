#include "shell.h"
#include "keyboard.h"
#include "io.h"
#include <stdint.h>

static void vga_putchar(char c) {
    static int pos = 0;
    volatile uint16_t *vga = (uint16_t *)0xB8000;
    if (c == '\n') pos += 80 - (pos % 80);
    else if (c == '\b') { if (pos > 0) { pos--; vga[pos] = 0x0F20; } }
    else vga[pos++] = (0x0F << 8) | c;
    if (pos >= 80 * 25) pos = 0;
}
static void vga_print(const char *s) { while (*s) vga_putchar(*s++); }

static void read_line(char *buf, int max) {
    int i = 0;
    while (i < max - 1) {
        char c = keyboard_getchar();
        if (c == '\n') { vga_putchar('\n'); break; }
        else if (c == '\b') { if (i > 0) { i--; vga_putchar('\b'); } }
        else { buf[i++] = c; vga_putchar(c); }
    }
    buf[i] = '\0';
}
static int strcmp_simple(const char *a, const char *b) {
    while (*a && *b && *a == *b) { a++; b++; }
    return *a - *b;
}

static void cmd_help(void) {
    vga_print("PSY-NEL OS Commands:\n");
    vga_print("  help   - Show this message\n");
    vga_print("  echo   - Print text\n");
    vga_print("  clear  - Clear screen\n");
    vga_print("  reboot - Restart the system\n");
}
static void cmd_echo(const char *args) { vga_print(args); vga_putchar('\n'); }
static void cmd_clear(void) {
    volatile uint16_t *vga = (uint16_t *)0xB8000;
    for (int i = 0; i < 80 * 25; i++) vga[i] = 0x0F20;
}
static void cmd_reboot(void) {
    outb(0x64, 0xFE);
    while (1) __asm__ volatile ("hlt");
}

void shell_run(void) {
    char line[256];
    vga_print("\nPSY-NEL OS v0.1\nType 'help' for commands.\n\n");
    while (1) {
        vga_print("PSY-NEL> ");
        read_line(line, sizeof(line));
        char *cmd = line, *args = line;
        while (*args && *args != ' ') args++;
        if (*args == ' ') { *args = '\0'; args++; }
        if (strcmp_simple(cmd, "help") == 0) cmd_help();
        else if (strcmp_simple(cmd, "echo") == 0) cmd_echo(args);
        else if (strcmp_simple(cmd, "clear") == 0) cmd_clear();
        else if (strcmp_simple(cmd, "reboot") == 0) cmd_reboot();
        else if (cmd[0] != '\0') {
            vga_print("Unknown command: ");
            vga_print(cmd);
            vga_putchar('\n');
        }
    }
}