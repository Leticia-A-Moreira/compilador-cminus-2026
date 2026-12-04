/* ==============================================================================
 * main.c - Programa principal do compilador C-
 *
 * Orquestra as fases, na ordem:
 *   1. Analise lexica + sintatica (yyparse): le o arquivo e monta a AST.
 *   2. Analise semantica (analisarSemantica): preenche a tabela de simbolos e
 *      verifica escopos, declaracoes e tipos.
 *   3. Se nao houve erros, imprime as tres saidas obrigatorias:
 *        - Tabela de Simbolos
 *        - AST (textual)
 *        - Codigo intermediario de tres enderecos
 *
 * Em qualquer erro (lexico, sintatico ou semantico) a compilacao e interrompida
 * antes da fase seguinte.
 *
 * Uso:  compilador [programa.cm]
 *
 * Para compilar SEM o gerador de codigo (enquanto o quad.c nao existe), use
 * -DSEM_QUAD; neste caso so a tabela de simbolos e a AST sao impressas.
 * ============================================================================== */

#include <stdio.h>
#include <stdlib.h>
#include "ast.h"
#include "symtab.h"
#include "analyze.h"
#ifndef SEM_QUAD
#include "quad.h"
#endif

/* Fornecidos pelo scanner (lexer.l) e pelo parser (parser.y) */
extern FILE  *yyin;
extern NoAST *arvoreRaiz;
extern int    numErrosSintaticos;
int yyparse(void);

static void imprimirCabecalho(const char *titulo)
{
    printf("\n==================== %s ====================\n", titulo);
}

int main(int argc, char **argv)
{
    if (argc > 2)
    {
        fprintf(stderr, "Uso: %s [programa.cm]\n", argv[0]);
        return 1;
    }

    if (argc == 2)
    {
        yyin = fopen(argv[1], "r");
        if (yyin == NULL)
        {
            fprintf(stderr, "Nao foi possivel abrir '%s'\n", argv[1]);
            return 1;
        }
    }
    else
    {
        yyin = stdin;
    }

    /* ---- Fase 1: lexica + sintatica ----
     * Um erro lexico encerra o programa dentro do proprio scanner. */
    int resultado = yyparse();
    if (argc == 2)
        fclose(yyin);

    /* yyparse pode devolver 0 mesmo depois de se recuperar de erros, por isso
     * tambem conferimos o contador. */
    if (resultado != 0 || numErrosSintaticos > 0)
    {
        printf("\nCompilacao interrompida: %d erro(s) sintatico(s).\n",
               numErrosSintaticos);
        return 1;
    }

    /* ---- Fase 2: semantica ---- */
    int errosSemanticos = analisarSemantica(arvoreRaiz);
    if (errosSemanticos > 0)
    {
        printf("\nCompilacao interrompida: %d erro(s) semantico(s).\n",
               errosSemanticos);
        liberarTabelaSimbolos();
        liberarAST(arvoreRaiz);
        return 1;
    }

    /* ---- Saidas obrigatorias ---- */

    /* 1. Tabela de simbolos (a funcao imprime o proprio cabecalho) */
    imprimirTabelaSimbolos();

    /* 2. AST em formato textual */
    imprimirCabecalho("AST");
    imprimirAST(arvoreRaiz, 0);

    /* 3. Codigo intermediario de tres enderecos */
#ifndef SEM_QUAD
    imprimirCabecalho("CODIGO INTERMEDIARIO (3 ENDERECOS)");
    gerarCodigoIntermediario(arvoreRaiz);
    imprimirCodigoIntermediario();
#endif

    liberarTabelaSimbolos();
    liberarAST(arvoreRaiz);
    return 0;
}
