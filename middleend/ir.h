
#ifndef IR_H
#define IR_H

#include "../frontend/ast.h"

/* The supported types in our Intermediate Representation */
typedef enum {
    IR_OBJECT,
    IR_ARRAY,
    IR_STRING,
    IR_NUMBER,
    IR_BOOLEAN,
    IR_NULL
} IRType;

/* Forward declarations */
typedef struct IRNode IRNode;
typedef struct IRPair IRPair;
typedef struct IRList IRList;

/* Object property */
struct IRPair {
    char *key;
    IRNode *value;
    IRPair *next;
};

/* Array element */
struct IRList {
    IRNode *value;
    IRList *next;
};

/* Typed Intermediate Representation node */
struct IRNode {
    IRType type;

    union {
        char *string;
        double number;
        int boolean;
        IRPair *object;
        IRList *array;
    } data;
};

/* Convert AST into Typed IR */
IRNode *ir_from_ast(ASTNode *root);

/* Display the Intermediate Representation */
void ir_print(IRNode *node, int indent);

/* Validate the Intermediate Representation */
int ir_validate(IRNode *node);

/* Release allocated memory */
void ir_free(IRNode *node);

#endif
