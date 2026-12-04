/* ==============================================================================
 * symtab.h - Tabela de Simbolos do compilador C-
 *
 * Implementada como tabela hash com encadeamento separado.
 * Armazena variaveis, vetores e funcoes, seus escopos, tipos, parametros
 * e todas as linhas do codigo-fonte em que cada identificador apareceu.
 * ============================================================================== */

#ifndef SYMTAB_H
#define SYMTAB_H

#include "ast.h"

#define TAM_TABELA 211
#define MAX_PARAMS 32
#define TAM_ESCOPO (TAM_NOME + 16)

typedef enum {
    SIMB_VAR,
    SIMB_VETOR,
    SIMB_FUNCAO
} CategoriaSimbolo;

// Lista encadeada com os numeros de linha onde o simbolo apareceu
typedef struct NoLinha {
    int numLinha;
    struct NoLinha *prox;
} NoLinha;

// Registro de um identificador na tabela de simbolos
typedef struct Simbolo {
    char nome[TAM_NOME];
    char escopo[TAM_ESCOPO];
    CategoriaSimbolo categoria;
    TipoDado tipoDado;
    int numParams;
    int paramEhVetor[MAX_PARAMS];
    NoLinha *linhas;
    struct Simbolo *prox;
} Simbolo;

void inicializarTabela(void);
Simbolo *inserirSimbolo(const char *nome, const char *escopo, CategoriaSimbolo categoria, TipoDado tipoDado, int linha);
void adicionarLinha(Simbolo *simb, int linha);
Simbolo *buscarNoEscopo(const char *nome, const char *escopo);
Simbolo *buscarSimbolo(const char *nome, const char *escopo);
void imprimirTabelaSimbolos(void);
void liberarTabelaSimbolos(void);

#endif