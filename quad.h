#ifndef QUAD_H
#define QUAD_H

#include "ast.h"

#define TAM_OPERANDO 64

typedef struct Instrucao3End {
    char operador[16];
    char resultado[TAM_OPERANDO];
    char arg1[TAM_OPERANDO];
    char arg2[TAM_OPERANDO];
    struct Instrucao3End *proxima;
} Instrucao3End;

void gerarCodigoIntermediario(NoAST *raiz);
void imprimirCodigoIntermediario(void);
void liberarCodigoIntermediario(void);

#endif
