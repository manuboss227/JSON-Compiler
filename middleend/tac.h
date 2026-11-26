
#ifndef TAC_H
#define TAC_H

#include "../frontend/ast.h"

/* Definitions come first so is_def() is a simple comparison */
typedef enum {
    TAC_OBJECT,     /* dst = OBJECT            */
    TAC_ARRAY,      /* dst = ARRAY             */
    TAC_STRING,     /* dst = STRING "text"     */
    TAC_NUMBER,     /* dst = NUMBER n          */
    TAC_BOOLEAN,    /* dst = BOOLEAN b         */
    TAC_NULL,       /* dst = NULL              */
    TAC_SETKEY,     /* dst["key"] = src        */
    TAC_APPEND      /* APPEND dst, src         */
} TACOp;

#define TAC_IS_DEF(op)       ((op) <= TAC_NULL)
#define TAC_IS_CONTAINER(op) ((op) == TAC_OBJECT || (op) == TAC_ARRAY)
#define TAC_IS_LEAF(op)      ((op) >= TAC_STRING && (op) <= TAC_NULL)

typedef struct {
    TACOp op;
    int dst;        /* temp defined, or container modified */
    int src;        /* temp stored (SETKEY / APPEND)        */
    int owner;      /* container whose body this belongs to */
    char *key;      /* SETKEY                               */
    char *str;      /* STRING                               */
    double num;     /* NUMBER                               */
    int boolean;    /* BOOLEAN                              */
} TACInstr;

typedef struct {
    TACInstr *code;
    int count;
    int capacity;
    int temp_count;
    int result;     /* temp holding the root value */
} TACProgram;

/* Build TAC for the whole AST */
TACProgram *tac_build(ASTNode *root);

/* Deep copy / release */
TACProgram *tac_clone(const TACProgram *program);
void tac_free(TACProgram *program);

/* Display */
void tac_print(const TACProgram *program, const char *title);

/* Rebuild the JSON text a program describes (compact form).
   Caller frees the result. Used to prove optimizations are safe. */
char *tac_render(const TACProgram *program);

#endif
