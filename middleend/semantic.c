
#include "semantic.h"

#include <stdio.h>
#include <string.h>

/* Check whether an object contains duplicate keys */
static int check_object(ASTPair *pair)
{
    int errors = 0;

    for (ASTPair *current = pair;
         current != NULL;
         current = current->next)
    {
        for (ASTPair *other = current->next;
             other != NULL;
             other = other->next)
        {
            if (strcmp(current->key, other->key) == 0)
            {
                fprintf(stderr,
                        "Semantic error: duplicate key '%s'\n",
                        current->key);

                errors++;
            }
        }

        errors += semantic_check(current->value);
    }

    return errors;
}

/* Check all node types recursively */
int semantic_check(ASTNode *root)
{
    if (root == NULL)
        return 0;

    switch (root->type)
    {
        case AST_OBJECT:
            return check_object(root->data.object);

        case AST_ARRAY:
        {
            int errors = 0;

            for (ASTList *item = root->data.array;
                 item != NULL;
                 item = item->next)
            {
                errors += semantic_check(item->value);
            }

            return errors;
        }

        case AST_STRING:
        case AST_NUMBER:
        case AST_BOOLEAN:
        case AST_NULL:
            return 0;
    }

    return 0;
}
