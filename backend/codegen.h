
#ifndef CODEGEN_H
#define CODEGEN_H

#include "../middleend/tac.h"

/* Generate a C program from (optimized) three-address code.
   Returns 1 on success, 0 on failure. */
int generate_c_code(const TACProgram *program, const char *filename);

#endif
