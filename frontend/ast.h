
#ifndef AST_H
#define AST_H

typedef enum {
    AST_OBJECT,
    AST_ARRAY,
    AST_STRING,
    AST_NUMBER,
    AST_BOOLEAN,
    AST_NULL
} ASTType;

typedef struct ASTNode ASTNode;
typedef struct ASTPair ASTPair;
typedef struct ASTList ASTList;

struct ASTPair {
    char *key;
    ASTNode *value;
    ASTPair *next;
};

struct ASTList {
    ASTNode *value;
    ASTList *next;
};

struct ASTNode {
    ASTType type;

    union {
        char *string;
        double number;
        int boolean;
        ASTPair *object;
        ASTList *array;
    } data;
};

/* Node constructors */
ASTNode *ast_string(char *value);
ASTNode *ast_number(double value);
ASTNode *ast_boolean(int value);
ASTNode *ast_null(void);
ASTNode *ast_object(ASTPair *members);
ASTNode *ast_array(ASTList *elements);

/* Object and array helpers */
ASTPair *ast_pair_new(char *key, ASTNode *value);
ASTPair *ast_pair_append(ASTPair *list, ASTPair *item);

ASTList *ast_list_new(ASTNode *value);
ASTList *ast_list_append(ASTList *list, ASTNode *value);

/* Display and memory management */
void ast_print(ASTNode *node, int indent);
void ast_free(ASTNode *node);

#endif
