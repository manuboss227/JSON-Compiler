
#include "optimizer.h"
#include "cfg.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Are two leaf definitions the same constant? */
static int same_constant(const TACInstr *a, const TACInstr *b)
{
    if (a->op != b->op)
        return 0;

    switch (a->op)
    {
        case TAC_STRING:  return strcmp(a->str, b->str) == 0;
        case TAC_NUMBER:  return a->num == b->num;
        case TAC_BOOLEAN: return a->boolean == b->boolean;
        case TAC_NULL:    return 1;
        default:          return 0;
    }
}

/*
 * Pass 1: common subexpression elimination (value numbering of
 * constants). A constant defined twice is defined once and reused.
 * Containers are never merged: each one is a distinct object.
 */
static int pass_cse(TACProgram *p, int *remap)
{
    int replaced = 0;

    for (int i = 0; i < p->count; i++)
    {
        const TACInstr *in = &p->code[i];
        if (!TAC_IS_LEAF(in->op))
            continue;

        for (int j = 0; j < i; j++)
        {
            const TACInstr *prev = &p->code[j];

            if (TAC_IS_LEAF(prev->op) &&
                remap[prev->dst] == prev->dst &&
                same_constant(prev, in))
            {
                remap[in->dst] = prev->dst;
                replaced++;
                break;
            }
        }
    }

    for (int i = 0; i < p->count; i++)
        if (p->code[i].op == TAC_SETKEY || p->code[i].op == TAC_APPEND)
            p->code[i].src = remap[p->code[i].src];

    p->result = remap[p->result];

    return replaced;
}

/*
 * Pass 2: dead code elimination. Work backwards from the root: an
 * instruction is live only if its result is (transitively) reachable
 * from the root value. Definitions orphaned by pass 1 disappear here.
 */
static int pass_dce(TACProgram *p)
{
    int *live = calloc(p->temp_count + 1, sizeof(int));
    int *keep = calloc(p->count + 1, sizeof(int));
    int removed = 0;

    live[p->result] = 1;

    for (int i = p->count - 1; i >= 0; i--)
    {
        const TACInstr *in = &p->code[i];

        if (in->op == TAC_SETKEY || in->op == TAC_APPEND)
        {
            if (live[in->dst]) { keep[i] = 1; live[in->src] = 1; }
        }
        else if (live[in->dst])
            keep[i] = 1;
    }

    int out = 0;
    for (int i = 0; i < p->count; i++)
    {
        if (keep[i])
            p->code[out++] = p->code[i];
        else
        {
            free(p->code[i].key);
            free(p->code[i].str);
            removed++;
        }
    }
    p->count = out;

    free(live);
    free(keep);
    return removed;
}

/* Pass 3: renumber temporaries densely, in definition order */
static void pass_renumber(TACProgram *p)
{
    int *map = malloc((p->temp_count + 1) * sizeof(int));
    for (int i = 0; i < p->temp_count; i++)
        map[i] = -1;

    int next = 0;
    for (int i = 0; i < p->count; i++)
        if (TAC_IS_DEF(p->code[i].op))
            map[p->code[i].dst] = next++;

    for (int i = 0; i < p->count; i++)
    {
        TACInstr *in = &p->code[i];
        in->dst = map[in->dst];
        if (in->src >= 0) in->src = map[in->src];
        in->owner = map[in->owner];
    }

    p->result = map[p->result];
    p->temp_count = next;
    free(map);
}

TACProgram *optimizer_run(const TACProgram *original)
{
    printf("\n========================================\n");
    printf("       CODE OPTIMIZATION PHASE\n");
    printf("========================================\n");

    TACProgram *p = tac_clone(original);
    int before = p->count;

    int *remap = malloc((p->temp_count + 1) * sizeof(int));
    for (int i = 0; i < p->temp_count; i++)
        remap[i] = i;

    int merged = pass_cse(p, remap);
    int dead = pass_dce(p);
    pass_renumber(p);

    free(remap);

    printf("\n--- Pass 1: common constant elimination ---\n");
    printf("Duplicate constants merged: %d\n", merged);
    printf("\n--- Pass 2: dead code elimination ---\n");
    printf("Unused instructions removed: %d\n", dead);
    printf("\n--- Pass 3: temporary renumbering ---\n");

    tac_print(p, "OPTIMIZED THREE-ADDRESS CODE");

    printf("\nInstructions: %d -> %d", before, p->count);
    if (before > 0)
        printf(" (%.0f%% smaller)", 100.0 * (before - p->count) / before);
    printf("\n");

    /* Prove the optimization did not change the value being built */
    char *a = tac_render(original);
    char *b = tac_render(p);
    int same = strcmp(a, b) == 0;
    free(a);
    free(b);

    printf("Semantics preserved: %s\n", same ? "yes" : "NO");

    ControlFlowGraph *cfg = cfg_build(p);
    printf("\nControl flow graph after optimization:");
    cfg_print(cfg, p);
    cfg_free(cfg);

    printf("\nOptimization completed.\n");
    printf("========================================\n");

    return p;
}
