
#ifndef CFG_H
#define CFG_H

#include "tac.h"

typedef enum {
    CFG_EDGE_ENTER,     /* control moves into a nested container */
    CFG_EDGE_RETURN     /* control returns to the enclosing container */
} CFGEdgeKind;

typedef struct {
    int id;
    int first;              /* index of first TAC instruction */
    int last;               /* index of last TAC instruction  */
    int container;          /* temp of the container this block builds */
    int depth;              /* nesting depth of that container */

    int successor_count;
    int successors[2];
    CFGEdgeKind kinds[2];
} BasicBlock;

typedef struct {
    BasicBlock *blocks;
    int block_count;
} ControlFlowGraph;

/* Split TAC into basic blocks and connect them */
ControlFlowGraph *cfg_build(const TACProgram *program);

/* Display blocks, edges and reachability */
void cfg_print(const ControlFlowGraph *cfg, const TACProgram *program);

void cfg_free(ControlFlowGraph *cfg);

#endif
