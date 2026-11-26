
%option noyywrap yylineno

%{
#include "parser.tab.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Track the current and starting column */
int yycolumn = 1;
int token_column = 1;

/* Convert JSON escape sequences into the real characters */
static char *unescape_string(const char *src, int len)
{
    char *out = malloc(len + 1);
    int j = 0;

    for (int i = 0; i < len; i++) {
        if (src[i] != '\\' || i + 1 >= len) {
            out[j++] = src[i];
            continue;
        }

        i++;
        switch (src[i]) {
            case 'n':  out[j++] = '\n'; break;
            case 't':  out[j++] = '\t'; break;
            case 'r':  out[j++] = '\r'; break;
            case 'b':  out[j++] = '\b'; break;
            case 'f':  out[j++] = '\f'; break;
            case '/':  out[j++] = '/';  break;
            case '\\': out[j++] = '\\'; break;
            case '"':  out[j++] = '"';  break;
            default:   out[j++] = src[i]; break;
        }
    }

    out[j] = '\0';
    return out;
}

#define YY_USER_ACTION do { \
    token_column = yycolumn; \
    for (int i = 0; i < yyleng; i++) { \
        if (yytext[i] == '\n') \
            yycolumn = 1; \
        else \
            yycolumn++; \
    } \
} while (0);
%}

DIGIT       [0-9]
NUMBER      -?(0|[1-9]{DIGIT}*)(\.[0-9]+)?([eE][+-]?[0-9]+)?
STRING      \"([^\"\\\n]|\\.)*\"

%%

[ \t\r\n]+      ;

"{"             return '{';
"}"             return '}';
"["             return '[';
"]"             return ']';
":"             return ':';
","             return ',';

"true"          return TRUE;
"false"         return FALSE;
"null"          return NULL_TOKEN;

{STRING}        {
                    yylval.string = unescape_string(yytext + 1, yyleng - 2);
                    return STRING;
                }

{NUMBER}        {
                    yylval.number = strtod(yytext, NULL);
                    return NUMBER;
                }

.               {
                    fprintf(stderr,
                        "Lexical error at line %d, column %d: unexpected character '%s'\n",
                        yylineno, token_column, yytext);
                    return INVALID;
                }

%%
