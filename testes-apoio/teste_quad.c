/* Teste manual do gerador de codigo intermediario: monta, na mao, a arvore
 * de um programa e imprime o codigo de tres enderecos, sem depender do parser.
 *
 *   int x[10];
 *   int soma(int a, int b) {
 *       return a + b;
 *   }
 *   void main(void) {
 *       int i;
 *       i = 0;
 *       while (i <= 9) {
 *           if (i != 5)
 *               x[i] = soma(i, 1);
 *           else
 *               x[i] = 0;
 *           i = i + 1;
 *       }
 *       output(x[0]);
 *   }
 */
#include <stdio.h>
#include "ast.h"
#include "quad.h"

static NoAST *num(int v, int linha)
{
    NoAST *no = criarNoExpressao(EXP_NUM, linha);
    no->valor = v;
    return no;
}

static NoAST *var(const char *nome, int linha)
{
    NoAST *no = criarNoExpressao(EXP_VAR, linha);
    snprintf(no->nome, TAM_NOME, "%s", nome);
    return no;
}

static NoAST *op(TipoOperador operador, NoAST *esq, NoAST *dir, int linha)
{
    NoAST *no = criarNoExpressao(EXP_OP, linha);
    no->operador = operador;
    no->filhos[0] = esq;
    no->filhos[1] = dir;
    return no;
}

int main(void)
{
    /* int x[10]; */
    NoAST *declX = criarNoDeclaracao(DECL_VETOR, TIPO_INT, "x", 10, 1);

    /* int soma(int a, int b) { return a + b; } */
    NoAST *paramA = criarNoDeclaracao(DECL_PARAM_VAR, TIPO_INT, "a", 0, 2);
    NoAST *paramB = criarNoDeclaracao(DECL_PARAM_VAR, TIPO_INT, "b", 0, 2);
    NoAST *params = adicionarIrmao(paramA, paramB);

    NoAST *ret = criarNoComando(CMD_RETURN, 3);
    ret->filhos[0] = op(OP_SOMA, var("a", 3), var("b", 3), 3);

    NoAST *blocoSoma = criarNoComando(CMD_BLOCO, 2);
    blocoSoma->filhos[1] = ret;

    NoAST *funcSoma = criarNoDeclaracao(DECL_FUNCAO, TIPO_INT, "soma", 0, 2);
    funcSoma->filhos[0] = params;
    funcSoma->filhos[1] = blocoSoma;

    /* i = 0; */
    NoAST *atribI = criarNoExpressao(EXP_ATRIBUICAO, 7);
    atribI->filhos[0] = var("i", 7);
    atribI->filhos[1] = num(0, 7);

    /* x[i] = soma(i, 1); */
    NoAST *chamada = criarNoExpressao(EXP_CHAMADA, 9);
    snprintf(chamada->nome, TAM_NOME, "soma");
    chamada->filhos[0] = adicionarIrmao(var("i", 9), num(1, 9));

    NoAST *alvoVetor = criarNoExpressao(EXP_VETOR, 9);
    snprintf(alvoVetor->nome, TAM_NOME, "x");
    alvoVetor->filhos[0] = var("i", 9);

    NoAST *atribVetor = criarNoExpressao(EXP_ATRIBUICAO, 9);
    atribVetor->filhos[0] = alvoVetor;
    atribVetor->filhos[1] = chamada;

    /* else: x[i] = 0; */
    NoAST *alvoVetorElse = criarNoExpressao(EXP_VETOR, 11);
    snprintf(alvoVetorElse->nome, TAM_NOME, "x");
    alvoVetorElse->filhos[0] = var("i", 11);

    NoAST *atribVetorElse = criarNoExpressao(EXP_ATRIBUICAO, 11);
    atribVetorElse->filhos[0] = alvoVetorElse;
    atribVetorElse->filhos[1] = num(0, 11);

    /* if (i != 5) ... else ... */
    NoAST *se = criarNoComando(CMD_IF, 8);
    se->filhos[0] = op(OP_DIF, var("i", 8), num(5, 8), 8);
    se->filhos[1] = atribVetor;
    se->filhos[2] = atribVetorElse;

    /* i = i + 1; */
    NoAST *incI = criarNoExpressao(EXP_ATRIBUICAO, 12);
    incI->filhos[0] = var("i", 12);
    incI->filhos[1] = op(OP_SOMA, var("i", 12), num(1, 12), 12);

    /* corpo do while */
    NoAST *corpoWhile = criarNoComando(CMD_BLOCO, 7);
    corpoWhile->filhos[1] = adicionarIrmao(se, incI);

    /* while (i <= 9) { ... } */
    NoAST *laco = criarNoComando(CMD_WHILE, 7);
    laco->filhos[0] = op(OP_MENORIGUAL, var("i", 7), num(9, 7), 7);
    laco->filhos[1] = corpoWhile;

    /* output(x[0]); */
    NoAST *acessoSaida = criarNoExpressao(EXP_VETOR, 14);
    snprintf(acessoSaida->nome, TAM_NOME, "x");
    acessoSaida->filhos[0] = num(0, 14);

    NoAST *saida = criarNoExpressao(EXP_CHAMADA, 14);
    snprintf(saida->nome, TAM_NOME, "output");
    saida->filhos[0] = acessoSaida;

    /* corpo de main */
    NoAST *comandosMain = adicionarIrmao(atribI, laco);
    comandosMain = adicionarIrmao(comandosMain, saida);

    NoAST *blocoMain = criarNoComando(CMD_BLOCO, 6);
    blocoMain->filhos[1] = comandosMain;

    NoAST *funcMain = criarNoDeclaracao(DECL_FUNCAO, TIPO_VOID, "main", 0, 6);
    funcMain->filhos[1] = blocoMain;

    /* programa completo */
    NoAST *programa = adicionarIrmao(declX, funcSoma);
    programa = adicionarIrmao(programa, funcMain);

    gerarCodigoIntermediario(programa);
    imprimirCodigoIntermediario();

    liberarCodigoIntermediario();
    liberarAST(programa);
    return 0;
}
