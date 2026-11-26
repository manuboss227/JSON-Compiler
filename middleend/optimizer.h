#ifndef OPTIMIZER_H
#define OPTIMIZER_H

#include "tac.h"

/* Run all optimization passes on a copy of the TAC, print a report,
   and return the optimized program (caller frees it). */
TACProgram *optimizer_run(const TACProgram *program);

#endif
