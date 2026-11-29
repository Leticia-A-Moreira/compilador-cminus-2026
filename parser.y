/* ==============================================================================
 * parser.y - Analisador sintatico (Bison) da linguagem C-
 *
 * ESQUELETO: por enquanto so declara os tokens e o tipo dos valores que o
 * scanner (lexer.l) devolve. A gramatica de verdade (Apendice A do Louden) e a
 * construcao da AST serao escritas no proximo passo.
 * ============================================================================== */

/* Este bloco vai tambem para o parser.tab.h, que o lexer.l inclui. Precisamos
 * do ast.h aqui porque a %union abaixo usa o tipo NoAST. */
%code requires {
#include "ast.h"
}

%{
#include <stdio.h>
#include <stdlib.h>

int  yylex(void);
void yyerror(const char *msg);
%}

/* Tipos dos valores que acompanham os tokens e as regras:
 *   num : valor de um numero  (token NUM)
 *   id  : texto de um identificador (token ID) - alocado com strdup no scanner
 *   no  : no da AST (usado pelas regras da gramatica) */
%union {
    int   num;
    char *id;
    NoAST *no;
}

/* Palavras reservadas */
%token IF ELSE INT RETURN VOID WHILE

/* Numero e identificador (carregam valor) */
%token <num> NUM
%token <id>  ID

/* Operadores */
%token SOMA SUBT MULT DIV
%token MENOR MENORIGUAL MAIOR MAIORIGUAL IGUAL DIF ATRIB

/* Delimitadores */
%token PONTOVIRG VIRGULA APAR FPAR ACOL FCOL ACHAVE FCHAVE

%start programa

%%

/* Gramatica provisoria (so aceita entrada vazia); sera substituida. */
programa : /* vazio */ ;

%%
