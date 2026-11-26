
#ifndef SYMBOL_TABLE_H
#define SYMBOL_TABLE_H

#include "../frontend/ast.h"

/* Types stored in the symbol table */
typedef enum {
    SYMBOL_OBJECT,
    SYMBOL_ARRAY,
    SYMBOL_STRING,
    SYMBOL_NUMBER,
    SYMBOL_BOOLEAN,
    SYMBOL_NULL
} SymbolType;

/* One symbol-table entry */
typedef struct SymbolEntry {
    char *name;
    char *scope;
    SymbolType type;
    struct SymbolEntry *next;
} SymbolEntry;

/* The complete symbol table */
typedef struct {
    SymbolEntry *head;
} SymbolTable;

/* Create a symbol table from an AST */
SymbolTable *symbol_table_build(ASTNode *root);

/* Display the symbol table */
void symbol_table_print(SymbolTable *table);

/* Release symbol-table memory */
void symbol_table_free(SymbolTable *table);

#endif
