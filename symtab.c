/* ==============================================================================
 * symtab.h - Tabela de Simbolos do compilador C-
 *
 * A tabela usa escopos hierarquicos: cada escopo possui um pai e a busca de um
 * simbolo pode subir pela cadeia ate o escopo global.
 * ============================================================================== */

#ifndef SYMTAB_H
#define SYMTAB_H

#include "ast.h"

#define TAM_TABELA 211
#define MAX_PARAMS 32

typedef enum {
    SIMB_VAR,
    SIMB_VETOR,
    SIMB_FUNCAO
} CategoriaSimbolo;

/* Escopo pai/filho. O campo 'proximo' serve para manter uma lista de todos
 * os escopos e permitir a impressao/liberacao ao final da compilacao. */
typedef struct Escopo {
    int id;
    char nome[TAM_NOME];
    struct Escopo *pai;
    struct Escopo *proximo;
} Escopo;

/* Lista encadeada com os numeros de linha em que o simbolo apareceu. */
typedef struct NoLinha {
    int numLinha;
    struct NoLinha *prox;
} NoLinha;

/* Registro de um identificador na tabela de simbolos. */
typedef struct Simbolo {
    char nome[TAM_NOME];
    Escopo *escopo;
    CategoriaSimbolo categoria;
    TipoDado tipoDado;
    int numParams;
    int paramEhVetor[MAX_PARAMS];
    NoLinha *linhas;
    struct Simbolo *prox;
} Simbolo;

/* Inicializacao e escopos. */
void inicializarTabela(void);
Escopo *criarEscopo(Escopo *pai, const char *nome);
Escopo *obterEscopoGlobal(void);
void liberarEscopos(void);

/* Simbolos. */
Simbolo *inserirSimbolo(const char *nome, Escopo *escopo,
                        CategoriaSimbolo categoria, TipoDado tipoDado,
                        int linha);
void adicionarLinha(Simbolo *simb, int linha);
Simbolo *buscarNoEscopo(const char *nome, const Escopo *escopo);
Simbolo *buscarSimbolo(const char *nome, const Escopo *escopo);

/* Saida e liberacao. */
void imprimirTabelaSimbolos(void);
void liberarTabelaSimbolos(void);

#endif
