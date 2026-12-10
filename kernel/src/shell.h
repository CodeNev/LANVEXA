#ifndef SHELL_H
#define SHELL_H

#include <stdint.h>

/* Must be called once before shell_run() with the HHDM offset provided
 * by Limine. Gives the shell a valid pointer to the VGA text buffer. */
void shell_set_hhdm(uint64_t hhdm_offset);

void shell_run(void);

#endif
