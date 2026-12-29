/* What the screens with circuits share */
#pragma once
#include "module.h"
#include "circuit/circuit.h"

/* Read a circuit, or raise an exception with the line of the mistake. Python
   frees the memory when the function that called this has ended. */
circuit_t *get_circuit(mp_obj_t text);
/* Copy the text of a value to a part. Resistors get no unit. */
void set_value(part_t *p, char const *text);
/* Type of the values that a part has */
void value_type(field_t *f, part_t const *p);
