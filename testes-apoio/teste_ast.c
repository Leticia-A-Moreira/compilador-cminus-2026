/* Teste manual da AST: monta, na mao, a arvore do programa
 *
 *   int x;
 *   void main(void) {
 *       x = 1 + 2;
 *       output(x);
 *   }
 */
#include <stdio.h>
#include "ast.h"

int main(void)
{
    /* int x; */
    NoAST *declX = criarNoDeclaracao(DECL_VAR, TIPO_INT, "x", 0, 1);

    /* x = 1 + 2; */
    NoAST *soma = criarNoExpressao(EXP_OP, 4);
    soma->operador = OP_SOMA;
    soma->filhos[0] = criarNoExpressao(EXP_NUM, 4);
    soma->filhos[0]->valor = 1;
    soma->filhos[1] = criarNoExpressao(EXP_NUM, 4);
    soma->filhos[1]->valor = 2;

    NoAST *atrib = criarNoExpressao(EXP_ATRIBUICAO, 4);
    atrib->filhos[0] = criarNoExpressao(EXP_VAR, 4);
    snprintf(atrib->filhos[0]->nome, TAM_NOME, "x");
    atrib->filhos[1] = soma;

    /* output(x); */
    NoAST *chamada = criarNoExpressao(EXP_CHAMADA, 5);
    snprintf(chamada->nome, TAM_NOME, "output");
    chamada->filhos[0] = criarNoExpressao(EXP_VAR, 5);
    snprintf(chamada->filhos[0]->nome, TAM_NOME, "x");

    /* bloco { ... }: filhos[0] = decls locais (nenhuma), filhos[1] = comandos */
    NoAST *bloco = criarNoComando(CMD_BLOCO, 3);
    bloco->filhos[1] = adicionarIrmao(atrib, chamada);

    /* void main(void) { ... } : filhos[0] = params (nenhum), filhos[1] = bloco */
    NoAST *main_ = criarNoDeclaracao(DECL_FUNCAO, TIPO_VOID, "main", 0, 3);
    main_->filhos[1] = bloco;

    NoAST *programa = adicionarIrmao(declX, main_);

    imprimirAST(programa, 0);
    liberarAST(programa);
    return 0;
}
