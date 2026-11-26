#ifndef INTERP_H
#define INTERP_H

#define MAX_OUTPUT_LEN 8192

extern char program_output[MAX_OUTPUT_LEN];

/* TAC table ko execute karta hai aur output generate karta hai */
void ir_execute(void);

#endif
