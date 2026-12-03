/* ==============================================================================
 * teste_parser.c - Ferramenta de apoio: roda scanner + parser e imprime a AST.
 * (nao faz parte do compilador final)
 *
 * Uso:  teste_parser arquivo.cm
 *   - sem erros sintaticos : imprime a AST;
 *   - com erros sintaticos : imprime as mensagens e nao imprime a AST.
 * ============================================================================== */

#include <stdio.h>
#include <stdlib.h>
#include "ast.h"

extern FILE  *yyin;
extern NoAST *arvoreRaiz;
extern int    numErrosSintaticos;
int yyparse(void);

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

    int resultado = yyparse();
    fclose(yyin);

    /* yyparse pode devolver 0 mesmo apos recuperar de erros; por isso tambem
     * conferimos o contador de erros sintaticos. */
    if (resultado != 0 || numErrosSintaticos > 0)
    {
        printf("\nCompilacao interrompida: %d erro(s) sintatico(s).\n", numErrosSintaticos);
        return 1;
    }

    imprimirAST(arvoreRaiz, 0);
    liberarAST(arvoreRaiz);
    return 0;
}
