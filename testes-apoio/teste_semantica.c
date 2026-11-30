/* ==============================================================================
 * teste_semantica.c - Testa symtab.c e analyze.c isoladamente usando ast.c
 * ============================================================================== */

#include <stdio.h>
#include "ast.h"
#include "symtab.h"
#include "analyze.h"

int main(void)
{
    int erros;

    /* ---- TESTE 1: Programa valido ----
     *   int x;
     *   void main(void) {
     *       x = input();
     *       output(x);
     *   }
     */
    NoAST *declX = criarNoDeclaracao(DECL_VAR, TIPO_INT, "x", 0, 1);

    NoAST *chamadaInput = criarNoExpressao(EXP_CHAMADA, 3);
    snprintf(chamadaInput->nome, TAM_NOME, "input");

    NoAST *atrib = criarNoExpressao(EXP_ATRIBUICAO, 3);
    atrib->filhos[0] = criarNoExpressao(EXP_VAR, 3);
    snprintf(atrib->filhos[0]->nome, TAM_NOME, "x");
    atrib->filhos[1] = chamadaInput;

    NoAST *chamadaOutput = criarNoExpressao(EXP_CHAMADA, 4);
    snprintf(chamadaOutput->nome, TAM_NOME, "output");
    chamadaOutput->filhos[0] = criarNoExpressao(EXP_VAR, 4);
    snprintf(chamadaOutput->filhos[0]->nome, TAM_NOME, "x");

    NoAST *bloco = criarNoComando(CMD_BLOCO, 2);
    bloco->filhos[1] = adicionarIrmao(atrib, chamadaOutput);

    NoAST *mainFunc = criarNoDeclaracao(DECL_FUNCAO, TIPO_VOID, "main", 0, 2);
    mainFunc->filhos[1] = bloco;

    NoAST *progValido = adicionarIrmao(declX, mainFunc);

    printf("=== TESTE 1 (Esperado: 0 erros) ===\n");
    erros = analisarSemantica(progValido);
    printf("Total de erros encontrados: %d\n", erros);
    imprimirTabelaSimbolos();

    liberarTabelaSimbolos();
    liberarAST(progValido);

    /* ---- TESTE 2: Programa com erros semanticos ----
     *   void NICOLAS;         (erro: variavel void)
     *   int main(void) {      (erro: main precisa ser void)
     *       RODRIGO = 10;     (erro: RODRIGO nao declarada)
     *   }
     */
    NoAST *declVoid = criarNoDeclaracao(DECL_VAR, TIPO_VOID, "NICOLAS", 0, 1);

    NoAST *atribZ = criarNoExpressao(EXP_ATRIBUICAO, 3);
    atribZ->filhos[0] = criarNoExpressao(EXP_VAR, 3);
    snprintf(atribZ->filhos[0]->nome, TAM_NOME, "RODRIGO");
    atribZ->filhos[1] = criarNoExpressao(EXP_NUM, 3);
    atribZ->filhos[1]->valor = 10;

    NoAST *bloco2 = criarNoComando(CMD_BLOCO, 2);
    bloco2->filhos[1] = atribZ;

    NoAST *mainErrada = criarNoDeclaracao(DECL_FUNCAO, TIPO_INT, "main", 0, 2);
    mainErrada->filhos[1] = bloco2;

    NoAST *progErro = adicionarIrmao(declVoid, mainErrada);

    printf("\n=== TESTE 2 (Esperado: 3 erros) ===\n");
    erros = analisarSemantica(progErro);
    printf("Total de erros encontrados: %d\n", erros);

    liberarTabelaSimbolos();
    liberarAST(progErro);

    return 0;
}