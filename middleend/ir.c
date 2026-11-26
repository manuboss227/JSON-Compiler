
#include "ir.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Allocate memory safely */
static void *ir_malloc(size_t size)
{
    void *memory = malloc(size);

    if (memory == NULL) {
        fprintf(stderr, "IR Error: Memory allocation failed.\n");
        exit(EXIT_FAILURE);
    }

    return memory;
}

/* Copy a string */
static char *ir_copy_string(const char *source)
{
    char *copy = malloc(strlen(source) + 1);

    if (copy == NULL) {
        fprintf(stderr, "IR Error: Memory allocation failed.\n");
        exit(EXIT_FAILURE);
    }

    strcpy(copy, source);
    return copy;
}

/* Create an IR node */
static IRNode *ir_new(IRType type)
{
    IRNode *node = ir_malloc(sizeof(IRNode));
    node->type = type;
    return node;
}

/* Convert an AST object into an IR object */
static IRPair *convert_pairs(ASTPair *source)
{
    if (source == NULL)
        return NULL;

    IRPair *head = NULL;
    IRPair *tail = NULL;

    while (source != NULL) {
        IRPair *item = ir_malloc(sizeof(IRPair));

        item->key = ir_copy_string(source->key);
        item->value = ir_from_ast(source->value);
        item->next = NULL;

        if (head == NULL)
            head = item;
        else
            tail->next = item;

        tail = item;
        source = source->next;
    }

    return head;
}

/* Convert an AST array into an IR array */
static IRList *convert_elements(ASTList *source)
{
    if (source == NULL)
        return NULL;

    IRList *head = NULL;
    IRList *tail = NULL;

    while (source != NULL) {
        IRList *item = ir_malloc(sizeof(IRList));

        item->value = ir_from_ast(source->value);
        item->next = NULL;

        if (head == NULL)
            head = item;
        else
            tail->next = item;

        tail = item;
        source = source->next;
    }

    return head;
}

/* Main AST-to-IR conversion function */
IRNode *ir_from_ast(ASTNode *root)
{
    if (root == NULL)
        return NULL;

    IRNode *node = NULL;

    switch (root->type) {

        case AST_OBJECT:
            node = ir_new(IR_OBJECT);
            node->data.object = convert_pairs(root->data.object);
            break;

        case AST_ARRAY:
            node = ir_new(IR_ARRAY);
            node->data.array = convert_elements(root->data.array);
            break;

        case AST_STRING:
            node = ir_new(IR_STRING);
            node->data.string = ir_copy_string(root->data.string);
            break;

        case AST_NUMBER:
            node = ir_new(IR_NUMBER);
            node->data.number = root->data.number;
            break;

        case AST_BOOLEAN:
            node = ir_new(IR_BOOLEAN);
            node->data.boolean = root->data.boolean;
            break;

        case AST_NULL:
            node = ir_new(IR_NULL);
            break;
    }

    return node;
}

/* Print indentation */
static void print_indent(int indent)
{
    for (int i = 0; i < indent; i++)
        printf("  ");
}

/* Display IR object properties */
static void print_pairs(IRPair *pair, int indent)
{
    while (pair != NULL) {
        print_indent(indent);
        printf("Key: %s\n", pair->key);

        ir_print(pair->value, indent + 1);
        pair = pair->next;
    }
}

/* Display IR array elements */
static void print_elements(IRList *list, int indent)
{
    while (list != NULL) {
        ir_print(list->value, indent);
        list = list->next;
    }
}

/* Print the Typed IR */
void ir_print(IRNode *node, int indent)
{
    if (node == NULL)
        return;

    print_indent(indent);

    switch (node->type) {

        case IR_OBJECT:
            printf("OBJECT\n");
            print_pairs(node->data.object, indent + 1);
            break;

        case IR_ARRAY:
            printf("ARRAY\n");
            print_elements(node->data.array, indent + 1);
            break;

        case IR_STRING:
            printf("STRING: \"%s\"\n", node->data.string);
            break;

        case IR_NUMBER:
            printf("NUMBER: %g\n", node->data.number);
            break;

        case IR_BOOLEAN:
            printf("BOOLEAN: %s\n",
                   node->data.boolean ? "true" : "false");
            break;

        case IR_NULL:
            printf("NULL\n");
            break;
    }
}

/* Free object properties */
static void free_pairs(IRPair *pair)
{
    while (pair != NULL) {
        IRPair *next = pair->next;

        free(pair->key);
        ir_free(pair->value);
        free(pair);

        pair = next;
    }
}

/* Free array elements */
static void free_elements(IRList *list)
{
    while (list != NULL) {
        IRList *next = list->next;

        ir_free(list->value);
        free(list);

        list = next;
    }
}

/* Free the complete IR tree */
void ir_free(IRNode *node)
{
    if (node == NULL)
        return;

    switch (node->type) {

        case IR_OBJECT:
            free_pairs(node->data.object);
            break;

        case IR_ARRAY:
            free_elements(node->data.array);
            break;

        case IR_STRING:
            free(node->data.string);
            break;

        case IR_NUMBER:
        case IR_BOOLEAN:
        case IR_NULL:
            break;
    }

    free(node);
}

/* Validate object properties */
static int validate_pairs(IRPair *pair)
{
    int valid = 1;

    while (pair != NULL) {
        if (pair->key == NULL) {
            fprintf(stderr, "IR Error: Object contains a missing key.\n");
            valid = 0;
        }

        if (pair->value == NULL) {
            fprintf(stderr, "IR Error: Object contains a missing value.\n");
            valid = 0;
        }
        else if (!ir_validate(pair->value)) {
            valid = 0;
        }

        pair = pair->next;
    }

    return valid;
}

/* Validate array elements */
static int validate_elements(IRList *list)
{
    int valid = 1;

    while (list != NULL) {
        if (list->value == NULL) {
            fprintf(stderr, "IR Error: Array contains an empty element.\n");
            valid = 0;
        }
        else if (!ir_validate(list->value)) {
            valid = 0;
        }

        list = list->next;
    }

    return valid;
}

/* Validate one IR node and its children */
int ir_validate(IRNode *node)
{
    if (node == NULL) {
        fprintf(stderr, "IR Error: Missing IR node.\n");
        return 0;
    }

    switch (node->type) {

        case IR_OBJECT:
            return validate_pairs(node->data.object);

        case IR_ARRAY:
            return validate_elements(node->data.array);

        case IR_STRING:
            if (node->data.string == NULL) {
                fprintf(stderr, "IR Error: Invalid string value.\n");
                return 0;
            }
            return 1;

        case IR_NUMBER:
            return 1;

        case IR_BOOLEAN:
            if (node->data.boolean != 0 &&
                node->data.boolean != 1) {
                fprintf(stderr, "IR Error: Invalid boolean value.\n");
                return 0;
            }
            return 1;

        case IR_NULL:
            return 1;

        default:
            fprintf(stderr, "IR Error: Unknown IR type.\n");
            return 0;
    }
}
