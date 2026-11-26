
#include "symbol_table.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Allocate memory safely */
static void *symbol_malloc(size_t size)
{
    void *memory = malloc(size);

    if (memory == NULL) {
        fprintf(stderr, "Symbol Table Error: Memory allocation failed.\n");
        exit(EXIT_FAILURE);
    }

    return memory;
}

/* Copy a string */
static char *symbol_copy(const char *source)
{
    char *copy = symbol_malloc(strlen(source) + 1);
    strcpy(copy, source);
    return copy;
}

/* Convert AST type into symbol-table type */
static SymbolType get_symbol_type(ASTNode *node)
{
    switch (node->type) {
        case AST_OBJECT:  return SYMBOL_OBJECT;
        case AST_ARRAY:   return SYMBOL_ARRAY;
        case AST_STRING:  return SYMBOL_STRING;
        case AST_NUMBER:  return SYMBOL_NUMBER;
        case AST_BOOLEAN: return SYMBOL_BOOLEAN;
        case AST_NULL:    return SYMBOL_NULL;
    }

    return SYMBOL_NULL;
}

/* Convert symbol type into readable text */
static const char *symbol_type_name(SymbolType type)
{
    switch (type) {
        case SYMBOL_OBJECT:  return "OBJECT";
        case SYMBOL_ARRAY:   return "ARRAY";
        case SYMBOL_STRING:  return "STRING";
        case SYMBOL_NUMBER:  return "NUMBER";
        case SYMBOL_BOOLEAN: return "BOOLEAN";
        case SYMBOL_NULL:    return "NULL";
    }

    return "UNKNOWN";
}

/* Create a scope path for a nested value */
static char *make_path(const char *parent, const char *child)
{
    int is_array_index = child[0] == '[';

    size_t length = strlen(parent) + strlen(child) + 2;
    char *path = symbol_malloc(length);

    if (parent[0] == '\0')
        snprintf(path, length, "%s", child);
    else if (is_array_index)
        snprintf(path, length, "%s%s", parent, child);
    else
        snprintf(path, length, "%s.%s", parent, child);

    return path;
}

/* Add an entry to the symbol table */
static void add_symbol(
    SymbolTable *table,
    const char *name,
    const char *scope,
    SymbolType type)
{
    SymbolEntry *entry = symbol_malloc(sizeof(SymbolEntry));

    entry->name = symbol_copy(name);
    entry->scope = symbol_copy(scope);
    entry->type = type;
    entry->next = NULL;

    if (table->head == NULL) {
        table->head = entry;
    } else {
        SymbolEntry *current = table->head;

        while (current->next != NULL)
            current = current->next;

        current->next = entry;
    }
}

/* Forward declaration for recursive traversal */
static void collect_symbols(
    SymbolTable *table,
    ASTNode *node,
    const char *scope);

/* Collect symbols from object properties */
static void collect_object(
    SymbolTable *table,
    ASTPair *pair,
    const char *scope)
{
    while (pair != NULL) {
        SymbolType type = get_symbol_type(pair->value);

        /* Register the object's key and value type */
        add_symbol(table, pair->key, scope, type);

        /* Build the path for nested values */
        char *child_path = make_path(scope, pair->key);

        /* Visit nested objects and arrays */
        collect_symbols(table, pair->value, child_path);

        free(child_path);
        pair = pair->next;
    }
}

/* Collect symbols from array elements */
static void collect_array(
    SymbolTable *table,
    ASTList *list,
    const char *scope)
{
    int index = 0;

    while (list != NULL) {
        char index_name[32];

        snprintf(index_name, sizeof(index_name), "[%d]", index);

        char *child_path = make_path(scope, index_name);

        collect_symbols(table, list->value, child_path);

        free(child_path);

        list = list->next;
        index++;
    }
}

/* Recursively visit the AST */
static void collect_symbols(
    SymbolTable *table,
    ASTNode *node,
    const char *scope)
{
    if (node == NULL)
        return;

    switch (node->type) {
        case AST_OBJECT:
            collect_object(table, node->data.object, scope);
            break;

        case AST_ARRAY:
            collect_array(table, node->data.array, scope);
            break;

        case AST_STRING:
        case AST_NUMBER:
        case AST_BOOLEAN:
        case AST_NULL:
            break;
    }
}

/* Build the complete symbol table */
SymbolTable *symbol_table_build(ASTNode *root)
{
    SymbolTable *table = symbol_malloc(sizeof(SymbolTable));

    table->head = NULL;

    if (root != NULL)
        collect_symbols(table, root, "");

    return table;
}

/* Print all symbol-table entries */
void symbol_table_print(SymbolTable *table)
{
    if (table == NULL)
        return;

    printf("\nSYMBOL TABLE\n");
    printf("--------------------------------------------------\n");
    printf("%-20s %-20s %-12s\n", "NAME", "SCOPE", "TYPE");
    printf("--------------------------------------------------\n");

    SymbolEntry *current = table->head;

    while (current != NULL) {
        printf("%-20s %-20s %-12s\n",
               current->name,
               current->scope[0] == '\0' ? "GLOBAL" : current->scope,
               symbol_type_name(current->type));

        current = current->next;
    }

    printf("--------------------------------------------------\n");
}

/* Free all symbol-table entries */
void symbol_table_free(SymbolTable *table)
{
    if (table == NULL)
        return;

    SymbolEntry *current = table->head;

    while (current != NULL) {
        SymbolEntry *next = current->next;

        free(current->name);
        free(current->scope);
        free(current);

        current = next;
    }

    free(table);
}
