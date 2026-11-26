
%code requires {
    #include "ast.h"
}

%{
#include <stdio.h>
#include <stdlib.h>
#include "ast.h"
#include "../middleend/semantic.h"
#include "../middleend/ir.h"
#include "../middleend/symbol_table.h"
#include "../middleend/tac.h"
#include "../middleend/cfg.h"
#include "../middleend/optimizer.h"
#include "../backend/codegen.h"
#include <string.h>



int yylex(void);
void yyerror(const char *message);
extern int yylineno;
extern FILE *yyin;
extern int token_column;

ASTNode *ast_root = NULL;
%}

%define parse.error detailed

%union {
    char *string;
    double number;
    ASTNode *node;
    ASTPair *pair;
    ASTList *list;
}

%token <string> STRING
%token <number> NUMBER

%token TRUE
%token FALSE
%token NULL_TOKEN
%token INVALID

%type <node> value object array
%type <pair> members pair
%type <list> elements

%start input

%%

input:
    value
    {
        ast_root = $1;
    }
    ;

value:
      object
        { $$ = $1; }
    | array
        { $$ = $1; }
    | STRING
        { $$ = ast_string($1); }
    | NUMBER
        { $$ = ast_number($1); }
    | TRUE
        { $$ = ast_boolean(1); }
    | FALSE
        { $$ = ast_boolean(0); }
    | NULL_TOKEN
        { $$ = ast_null(); }
    ;

object:
      '{' '}'
        { $$ = ast_object(NULL); }
    | '{' members '}'
        { $$ = ast_object($2); }
    ;

members:
      pair
        { $$ = $1; }
    | members ',' pair
        { $$ = ast_pair_append($1, $3); }
    ;

pair:
    STRING ':' value
    {
        $$ = ast_pair_new($1, $3);
    }
    ;

array:
      '[' ']'
        { $$ = ast_array(NULL); }
    | '[' elements ']'
        { $$ = ast_array($2); }
    ;

elements:
      value
        { $$ = ast_list_new($1); }
    | elements ',' value
        { $$ = ast_list_append($1, $3); }
    ;

%%

void yyerror(const char *message)
{
    fprintf(stderr,
            "Syntax error at line %d, column %d: %s\n",
            yylineno,
            token_column,
            message);
}



int main(int argc, char **argv)
{
    const char *input_path = NULL;
    const char *output_path = "generated.c";

    for (int i = 1; i < argc; i++)
    {
        if (strcmp(argv[i], "-o") == 0 && i + 1 < argc)
            output_path = argv[++i];
        else
            input_path = argv[i];
    }

    if (input_path != NULL)
    {
        yyin = fopen(input_path, "r");

        if (yyin == NULL)
        {
            perror(input_path);
            return 1;
        }
    }

    printf("JSONC Compiler\n");

    if (input_path == NULL)
        printf("Enter your JSON input (Ctrl-D to finish):\n\n");

    int result = yyparse();

    if (result == 0 && ast_root != NULL)
    {
        printf("\nSyntax analysis successful!\n");

        printf("\nRunning semantic analysis...\n");

        int errors = semantic_check(ast_root);

        if (errors > 0)
        {
            fprintf(stderr,
                    "Semantic analysis failed with %d error(s).\n",
                    errors);
        }
        else
        {
            printf("Semantic analysis successful!\n");

            /* Build and display Symbol Table */
            printf("\nBuilding Symbol Table...\n");

            SymbolTable *table = symbol_table_build(ast_root);

            symbol_table_print(table);

            symbol_table_free(table);

            /* Display Abstract Syntax Tree */
            printf("\nAbstract Syntax Tree:\n");
            ast_print(ast_root, 0);

            /* Generate Typed IR */
            printf("\nConverting AST to Typed IR...\n");

            IRNode *ir = ir_from_ast(ast_root);

            /* Validate Typed IR */
            printf("\nValidating Typed IR...\n");

            if (ir_validate(ir))
            {
                printf("IR validation successful!\n");

                printf("\nTyped Intermediate Representation:\n");
                ir_print(ir, 0);

                printf("\nIR generation successful!\n");

                /* Generate Three-Address Code */
                TACProgram *tac = tac_build(ast_root);
                tac_print(tac, "THREE-ADDRESS CODE (TAC)");

                /* Build the CFG from the real TAC */
                printf("\nBuilding Control Flow Graph...\n");
                ControlFlowGraph *cfg = cfg_build(tac);
                cfg_print(cfg, tac);
                cfg_free(cfg);

                /* Optimize the real TAC */
                printf("\nRunning Code Optimization...\n");
                TACProgram *optimized = optimizer_run(tac);

                /* Back end: emit C source from the OPTIMIZED TAC */
                printf("\nGenerating C code from optimized TAC -> %s\n", output_path);

                if (generate_c_code(optimized, output_path))
                    printf("Code generation successful!\n");
                else
                    fprintf(stderr, "Code generation failed!\n");

                tac_free(optimized);
                tac_free(tac);
            }
            else
            {
                fprintf(stderr, "IR validation failed!\n");
            }

            /* Free IR memory */
            ir_free(ir);
        }
    }

    /* Free AST memory */
    ast_free(ast_root);

    return result;
}
