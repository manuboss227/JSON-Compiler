
#include "tac.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void *xmalloc(size_t size)
{
    void *m = malloc(size);
    if (m == NULL) {
        fprintf(stderr, "TAC Error: Memory allocation failed.\n");
        exit(EXIT_FAILURE);
    }
    return m;
}

static char *xstrdup(const char *s)
{
    char *c = xmalloc(strlen(s) + 1);
    strcpy(c, s);
    return c;
}

/* Append an instruction and return its index */
static int emit(TACProgram *p, TACOp op, int dst, int owner)
{
    if (p->count == p->capacity) {
        p->capacity = p->capacity ? p->capacity * 2 : 32;
        p->code = realloc(p->code, p->capacity * sizeof(TACInstr));
        if (p->code == NULL) {
            fprintf(stderr, "TAC Error: Memory allocation failed.\n");
            exit(EXIT_FAILURE);
        }
    }

    TACInstr *i = &p->code[p->count];
    memset(i, 0, sizeof(*i));
    i->op = op;
    i->dst = dst;
    i->src = -1;
    i->owner = owner;

    return p->count++;
}

/* Generate TAC recursively. `parent` is the enclosing container temp
   (-1 for the root). Containers own their own block; leaves belong
   to the container they sit in. */
static int gen(TACProgram *p, ASTNode *node, int parent)
{
    int t = p->temp_count++;
    int is_container = node->type == AST_OBJECT || node->type == AST_ARRAY;
    int owner = (is_container || parent < 0) ? t : parent;

    switch (node->type)
    {
        case AST_OBJECT:
        {
            emit(p, TAC_OBJECT, t, owner);

            for (ASTPair *pair = node->data.object; pair; pair = pair->next)
            {
                int v = gen(p, pair->value, t);
                int idx = emit(p, TAC_SETKEY, t, t);
                p->code[idx].src = v;
                p->code[idx].key = xstrdup(pair->key);
            }
            break;
        }

        case AST_ARRAY:
        {
            emit(p, TAC_ARRAY, t, owner);

            for (ASTList *item = node->data.array; item; item = item->next)
            {
                int v = gen(p, item->value, t);
                int idx = emit(p, TAC_APPEND, t, t);
                p->code[idx].src = v;
            }
            break;
        }

        case AST_STRING:
        {
            int idx = emit(p, TAC_STRING, t, owner);
            p->code[idx].str = xstrdup(node->data.string);
            break;
        }

        case AST_NUMBER:
        {
            int idx = emit(p, TAC_NUMBER, t, owner);
            p->code[idx].num = node->data.number;
            break;
        }

        case AST_BOOLEAN:
        {
            int idx = emit(p, TAC_BOOLEAN, t, owner);
            p->code[idx].boolean = node->data.boolean;
            break;
        }

        case AST_NULL:
            emit(p, TAC_NULL, t, owner);
            break;
    }

    return t;
}

TACProgram *tac_build(ASTNode *root)
{
    TACProgram *p = xmalloc(sizeof(TACProgram));
    memset(p, 0, sizeof(*p));
    p->result = -1;

    if (root != NULL)
        p->result = gen(p, root, -1);

    return p;
}

TACProgram *tac_clone(const TACProgram *src)
{
    TACProgram *p = xmalloc(sizeof(TACProgram));
    *p = *src;
    p->capacity = src->count > 0 ? src->count : 1;
    p->code = xmalloc(p->capacity * sizeof(TACInstr));

    for (int i = 0; i < src->count; i++)
    {
        p->code[i] = src->code[i];
        if (src->code[i].key) p->code[i].key = xstrdup(src->code[i].key);
        if (src->code[i].str) p->code[i].str = xstrdup(src->code[i].str);
    }

    return p;
}

void tac_free(TACProgram *p)
{
    if (p == NULL)
        return;

    for (int i = 0; i < p->count; i++)
    {
        free(p->code[i].key);
        free(p->code[i].str);
    }

    free(p->code);
    free(p);
}

static void print_escaped(const char *s)
{
    putchar('"');
    for (; *s; s++)
    {
        switch (*s)
        {
            case '"':  fputs("\\\"", stdout); break;
            case '\\': fputs("\\\\", stdout); break;
            case '\n': fputs("\\n", stdout);  break;
            case '\t': fputs("\\t", stdout);  break;
            case '\r': fputs("\\r", stdout);  break;
            default:   putchar(*s);
        }
    }
    putchar('"');
}

void tac_print(const TACProgram *p, const char *title)
{
    printf("\n%s\n", title);
    printf("----------------------------------------\n");

    if (p == NULL || p->count == 0)
    {
        printf("No code.\n");
        return;
    }

    for (int i = 0; i < p->count; i++)
    {
        const TACInstr *in = &p->code[i];
        printf("%3d: ", i);

        switch (in->op)
        {
            case TAC_OBJECT:  printf("t%d = OBJECT\n", in->dst); break;
            case TAC_ARRAY:   printf("t%d = ARRAY\n", in->dst);  break;
            case TAC_STRING:
                printf("t%d = STRING ", in->dst);
                print_escaped(in->str);
                putchar('\n');
                break;
            case TAC_NUMBER:  printf("t%d = NUMBER %.15g\n", in->dst, in->num); break;
            case TAC_BOOLEAN: printf("t%d = BOOLEAN %s\n", in->dst, in->boolean ? "true" : "false"); break;
            case TAC_NULL:    printf("t%d = NULL\n", in->dst); break;
            case TAC_SETKEY:
                printf("t%d[", in->dst);
                print_escaped(in->key);
                printf("] = t%d\n", in->src);
                break;
            case TAC_APPEND:  printf("APPEND t%d, t%d\n", in->dst, in->src); break;
        }
    }

    printf("----------------------------------------\n");
    printf("%d instruction(s), %d temporaries, root = t%d\n",
           p->count, p->temp_count, p->result);
}

/* ---------- Rendering (semantic check for the optimizer) ---------- */

typedef struct { char *s; size_t len, cap; } Buf;

static void put(Buf *b, const char *text)
{
    size_t n = strlen(text);
    if (b->len + n + 1 > b->cap) {
        b->cap = (b->len + n + 1) * 2;
        b->s = realloc(b->s, b->cap);
        if (b->s == NULL) { fprintf(stderr, "TAC Error: out of memory.\n"); exit(EXIT_FAILURE); }
    }
    memcpy(b->s + b->len, text, n + 1);
    b->len += n;
}

static void put_escaped(Buf *b, const char *s)
{
    put(b, "\"");
    for (; *s; s++)
    {
        char tmp[8];
        switch (*s)
        {
            case '"':  put(b, "\\\""); break;
            case '\\': put(b, "\\\\"); break;
            case '\n': put(b, "\\n");  break;
            case '\t': put(b, "\\t");  break;
            case '\r': put(b, "\\r");  break;
            default:   tmp[0] = *s; tmp[1] = 0; put(b, tmp);
        }
    }
    put(b, "\"");
}

static void render(const TACProgram *p, int t, Buf *b)
{
    const TACInstr *def = NULL;

    for (int i = 0; i < p->count; i++)
        if (TAC_IS_DEF(p->code[i].op) && p->code[i].dst == t) { def = &p->code[i]; break; }

    if (def == NULL) { put(b, "<undefined>"); return; }

    char num[64];

    switch (def->op)
    {
        case TAC_OBJECT:
        {
            int first = 1;
            put(b, "{");
            for (int i = 0; i < p->count; i++)
            {
                const TACInstr *in = &p->code[i];
                if (in->op != TAC_SETKEY || in->dst != t) continue;
                if (!first) put(b, ",");
                first = 0;
                put_escaped(b, in->key);
                put(b, ":");
                render(p, in->src, b);
            }
            put(b, "}");
            break;
        }
        case TAC_ARRAY:
        {
            int first = 1;
            put(b, "[");
            for (int i = 0; i < p->count; i++)
            {
                const TACInstr *in = &p->code[i];
                if (in->op != TAC_APPEND || in->dst != t) continue;
                if (!first) put(b, ",");
                first = 0;
                render(p, in->src, b);
            }
            put(b, "]");
            break;
        }
        case TAC_STRING:  put_escaped(b, def->str); break;
        case TAC_NUMBER:  snprintf(num, sizeof num, "%.17g", def->num); put(b, num); break;
        case TAC_BOOLEAN: put(b, def->boolean ? "true" : "false"); break;
        case TAC_NULL:    put(b, "null"); break;
        default: break;
    }
}

char *tac_render(const TACProgram *p)
{
    Buf b = {0};
    put(&b, "");
    if (p->result >= 0)
        render(p, p->result, &b);
    return b.s;
}
