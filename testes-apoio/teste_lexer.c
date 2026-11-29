/* ==============================================================================
 * teste_lexer.c - Ferramenta de apoio: roda SO o scanner e lista os tokens.
 * (nao faz parte do compilador final)
 *
 * Uso:  teste_lexer arquivo.cm
 * Saida: uma linha por token:  LINHA  TOKEN  [valor]
 * ============================================================================== */

#include <stdio.h>
#include <stdlib.h>
#include "ast.h"
#include "parser.tab.h"

extern FILE *yyin;
extern int   yylineno;
int yylex(void);

/* O parser.tab.c exige que alguem defina yyerror; aqui nao sera chamada. */
void yyerror(const char *msg)
{
    fprintf(stderr, "%s\n", msg);
}

static const char *nomeToken(int t)
{
    switch (t)
    {
    case IF:         return "IF";
    case ELSE:       return "ELSE";
    case INT:        return "INT";
    case RETURN:     return "RETURN";
    case VOID:       return "VOID";
    case WHILE:      return "WHILE";
    case NUM:        return "NUM";
    case ID:         return "ID";
    case SOMA:       return "SOMA";
    case SUBT:       return "SUBT";
    case MULT:       return "MULT";
    case DIV:        return "DIV";
    case MENOR:      return "MENOR";
    case MENORIGUAL: return "MENORIGUAL";
    case MAIOR:      return "MAIOR";
    case MAIORIGUAL: return "MAIORIGUAL";
    case IGUAL:      return "IGUAL";
    case DIF:        return "DIF";
    case ATRIB:      return "ATRIB";
    case PONTOVIRG:  return "PONTOVIRG";
    case VIRGULA:    return "VIRGULA";
    case APAR:       return "APAR";
    case FPAR:       return "FPAR";
    case ACOL:       return "ACOL";
    case FCOL:       return "FCOL";
    case ACHAVE:     return "ACHAVE";
    case FCHAVE:     return "FCHAVE";
    default:         return "DESCONHECIDO";
    }
}

int main(int argc, char **argv)
{
    if (argc != 2)
    {
        fprintf(stderr, "Uso: %s arquivo.cm\n", argv[0]);
        return 1;
    }

    yyin = fopen(argv[1], "r");
    if (yyin == NULL)
    {
        fprintf(stderr, "Nao foi possivel abrir '%s'\n", argv[1]);
        return 1;
    }

    int t;
    while ((t = yylex()) != 0) /* yylex devolve 0 no fim do arquivo */
    {
        printf("%3d  %-10s", yylineno, nomeToken(t));
        if (t == NUM)
            printf("  %d", yylval.num);
        else if (t == ID)
            printf("  %s", yylval.id);
        printf("\n");
    }

    fclose(yyin);
    return 0;
}
