#pragma once
/* Prepare port_calloc() and the others, when the module is imported */
void memory_init(void);
/* Number of blocks in use, for the tests */
int memory_blocks(void);
/* 1 if there wasn't enough memory since the last call */
int memory_failed(void);
