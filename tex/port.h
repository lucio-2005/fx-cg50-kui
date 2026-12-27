/* Included before each file of this folder: gives it memory from kui */
#pragma once
#include <stdlib.h>
#include <string.h>
#include "port/port.h"

#define malloc(size)       port_calloc(1, size)
#define calloc(n, size)    port_calloc(n, size)
#define realloc(ptr, size) port_realloc(ptr, size)
/* Without arguments, because this is also the name of a field in TeX_Env */
#define free               port_free
