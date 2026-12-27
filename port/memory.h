#pragma once
/* Prepare port_calloc() and the others, when the module is imported */
void memory_init(void);
/* Number of blocks in use, for the tests */
int memory_blocks(void);
