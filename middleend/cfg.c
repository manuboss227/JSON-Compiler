
#include "cfg.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * Leaders: instruction 0, and any instruction whose owner container
 * differs from the previous instruction's. Each container's body is
 * therefore its own basic block, and a nested container interrupts
 * its parent's block. JSON has no branches or loops, so control
 * flow is a straight chain: enter child -> ... -> return to parent.
 */
ControlFlowGraph *cfg_build(const TACProgram *p)
{
    ControlFlowGraph *cfg = calloc(1, sizeof(ControlFlowGraph));
    if (cfg == NULL) { fprintf(stderr, "CFG Error: out of memory.\n"); exit(EXIT_FAILURE); }

    if (p->count == 0)
        return cfg;

    /* parent_of[] lets us compute nesting depth */
    int *parent_of = malloc((p->temp_count + 1) * sizeof(int));
    for (int i = 0; i < p->temp_count; i++)
        parent_of[i] = -1;

    for (int i = 0; i < p->count; i++)
        if (p->code[i].op == TAC_SETKEY || p->code[i].op == TAC_APPEND)
            parent_of[p->code[i].src] = p->code[i].dst;

    cfg->blocks = calloc(p->count, sizeof(BasicBlock));

    for (int i = 0; i < p->count; i++)
    {
        if (i == 0 || p->code[i].owner != p->code[i - 1].owner)
        {
            BasicBlock *b = &cfg->blocks[cfg->block_count];
            b->id = cfg->block_count;
            b->first = i;
            b->container = p->code[i].owner;

            int depth = 0;
            for (int t = parent_of[b->container]; t != -1; t = parent_of[t])
                depth++;
            b->depth = depth;

            cfg->block_count++;
        }

        cfg->blocks[cfg->block_count - 1].last = i;
    }

    for (int k = 0; k + 1 < cfg->block_count; k++)
    {
        BasicBlock *b = &cfg->blocks[k];
        const TACInstr *next_first = &p->code[cfg->blocks[k + 1].first];

        b->successors[0] = k + 1;
        b->kinds[0] = TAC_IS_CONTAINER(next_first->op) ? CFG_EDGE_ENTER : CFG_EDGE_RETURN;
        b->successor_count = 1;
    }

    free(parent_of);
    return cfg;
}

void cfg_print(const ControlFlowGraph *cfg, const TACProgram *p)
{
    printf("\nCONTROL FLOW GRAPH (CFG)\n");
    printf("========================================\n");

    if (cfg->block_count == 0)
    {
        printf("Empty graph.\n");
        return;
    }

    int max_depth = 0;

    for (int i = 0; i < cfg->block_count; i++)
    {
        const BasicBlock *b = &cfg->blocks[i];
        if (b->depth > max_depth) max_depth = b->depth;

        printf("\nB%d  (builds t%d, depth %d, instructions %d-%d)\n",
               b->id, b->container, b->depth, b->first, b->last);

        for (int j = b->first; j <= b->last; j++)
        {
            const TACInstr *in = &p->code[j];
            printf("    %s", "");
            switch (in->op)
            {
                case TAC_OBJECT:  printf("t%d = OBJECT\n", in->dst); break;
                case TAC_ARRAY:   printf("t%d = ARRAY\n", in->dst); break;
                case TAC_STRING:  printf("t%d = STRING \"%s\"\n", in->dst, in->str); break;
                case TAC_NUMBER:  printf("t%d = NUMBER %.15g\n", in->dst, in->num); break;
                case TAC_BOOLEAN: printf("t%d = BOOLEAN %s\n", in->dst, in->boolean ? "true" : "false"); break;
                case TAC_NULL:    printf("t%d = NULL\n", in->dst); break;
                case TAC_SETKEY:  printf("t%d[\"%s\"] = t%d\n", in->dst, in->key, in->src); break;
                case TAC_APPEND:  printf("APPEND t%d, t%d\n", in->dst, in->src); break;
            }
        }

        printf("  Successors: ");
        if (b->successor_count == 0)
            printf("None (exit)");
        for (int s = 0; s < b->successor_count; s++)
            printf("%sB%d [%s]", s ? ", " : "", b->successors[s],
                   b->kinds[s] == CFG_EDGE_ENTER ? "enter" : "return");
        printf("\n");
    }

    /* Reachability from the entry block */
    int *seen = calloc(cfg->block_count, sizeof(int));
    int *stack = malloc(cfg->block_count * sizeof(int));
    int top = 0, reachable = 0;

    stack[top++] = 0;
    seen[0] = 1;

    while (top > 0)
    {
        const BasicBlock *b = &cfg->blocks[stack[--top]];
        reachable++;

        for (int s = 0; s < b->successor_count; s++)
            if (!seen[b->successors[s]])
            {
                seen[b->successors[s]] = 1;
                stack[top++] = b->successors[s];
            }
    }

    printf("\n========================================\n");
    printf("Blocks: %d, reachable from B0: %d, max nesting depth: %d\n",
           cfg->block_count, reachable, max_depth);

    free(seen);
    free(stack);
}

void cfg_free(ControlFlowGraph *cfg)
{
    if (cfg == NULL)
        return;

    free(cfg->blocks);
    free(cfg);
}
