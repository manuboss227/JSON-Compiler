
#include "ast.h"
#include <stdio.h>
#include <stdlib.h>

static void *checked_malloc(size_t size)
{
    void *memory = malloc(size);

    if (memory == NULL) {
        fprintf(stderr, "Memory allocation failed\n");
        exit(EXIT_FAILURE);
    }

    return memory;
}

ASTNode *ast_string(char *value)
{
    ASTNode *node = checked_malloc(sizeof(ASTNode));
    node->type = AST_STRING;
    node->data.string = value;
    return node;
}

ASTNode *ast_number(double value)
{
    ASTNode *node = checked_malloc(sizeof(ASTNode));
    node->type = AST_NUMBER;
    node->data.number = value;
    return node;
}

ASTNode *ast_boolean(int value)
{
    ASTNode *node = checked_malloc(sizeof(ASTNode));
    node->type = AST_BOOLEAN;
    node->data.boolean = value;
    return node;
}

ASTNode *ast_null(void)
{
    ASTNode *node = checked_malloc(sizeof(ASTNode));
    node->type = AST_NULL;
    return node;
}

ASTNode *ast_object(ASTPair *members)
{
    ASTNode *node = checked_malloc(sizeof(ASTNode));
    node->type = AST_OBJECT;
    node->data.object = members;
    return node;
}

ASTNode *ast_array(ASTList *elements)
{
    ASTNode *node = checked_malloc(sizeof(ASTNode));
    node->type = AST_ARRAY;
    node->data.array = elements;
    return node;
}

ASTPair *ast_pair_new(char *key, ASTNode *value)
{
    ASTPair *pair = checked_malloc(sizeof(ASTPair));

    pair->key = key;
    pair->value = value;
    pair->next = NULL;

    return pair;
}

ASTPair *ast_pair_append(ASTPair *list, ASTPair *item)
{
    if (list == NULL)
        return item;

    ASTPair *current = list;

    while (current->next != NULL)
        current = current->next;

    current->next = item;
    return list;
}

ASTList *ast_list_new(ASTNode *value)
{
    ASTList *item = checked_malloc(sizeof(ASTList));

    item->value = value;
    item->next = NULL;

    return item;
}

ASTList *ast_list_append(ASTList *list, ASTNode *value)
{
    ASTList *item = ast_list_new(value);

    if (list == NULL)
        return item;

    ASTList *current = list;

    while (current->next != NULL)
        current = current->next;

    current->next = item;
    return list;
}

static void print_indent(int indent)
{
    for (int i = 0; i < indent; i++)
        printf(" ");
}

void ast_print(ASTNode *node, int indent)
{
    if (node == NULL)
        return;

    switch (node->type) {

        case AST_OBJECT: {
            printf("{");

            ASTPair *pair = node->data.object;

            if (pair != NULL)
                printf("\n");

            while (pair != NULL) {
                print_indent(indent + 2);
                printf("\"%s\": ", pair->key);
                ast_print(pair->value, indent + 2);

                if (pair->next != NULL)
                    printf(",");

                printf("\n");
                pair = pair->next;
            }

            if (node->data.object != NULL)
                print_indent(indent);

            printf("}");
            break;
        }

        case AST_ARRAY: {
            printf("[");

            ASTList *item = node->data.array;

            if (item != NULL)
                printf("\n");

            while (item != NULL) {
                print_indent(indent + 2);
                ast_print(item->value, indent + 2);

                if (item->next != NULL)
                    printf(",");

                printf("\n");
                item = item->next;
            }

            if (node->data.array != NULL)
                print_indent(indent);

            printf("]");
            break;
        }

        case AST_STRING:
            printf("\"%s\"", node->data.string);
            break;

        case AST_NUMBER:
            printf("%g", node->data.number);
            break;

        case AST_BOOLEAN:
            printf("%s", node->data.boolean ? "true" : "false");
            break;

        case AST_NULL:
            printf("null");
            break;
    }
}

void ast_free(ASTNode *node)
{
    if (node == NULL)
        return;

    if (node->type == AST_STRING) {
        free(node->data.string);
    }

    else if (node->type == AST_OBJECT) {
        ASTPair *pair = node->data.object;

        while (pair != NULL) {
            ASTPair *next = pair->next;

            free(pair->key);
            ast_free(pair->value);
            free(pair);

            pair = next;
        }
    }

    else if (node->type == AST_ARRAY) {
        ASTList *item = node->data.array;

        while (item != NULL) {
            ASTList *next = item->next;

            ast_free(item->value);
            free(item);

            item = next;
        }
    }

    free(node);
}
