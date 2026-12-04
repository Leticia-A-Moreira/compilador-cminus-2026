/* ==============================================================================
 * symtab.c - Implementacao da Tabela de Simbolos (Hash com encadeamento)
 * ============================================================================== */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "symtab.h"

static Simbolo *tabela[TAM_TABELA];

// Calcula o indice na tabela hash combinando nome e escopo
static unsigned int calcularHash(const char *nome, const char *escopo)
{
    unsigned int hash = 0;
    int i;

    for (i = 0; nome[i] != '\0'; i++) {
        hash = (hash * 31 + (unsigned char)nome[i]) % TAM_TABELA;
    }
    for (i = 0; escopo[i] != '\0'; i++) {
        hash = (hash * 31 + (unsigned char)escopo[i]) % TAM_TABELA;
    }

    return hash;
}

/* Zera a tabela e cadastra as funcoes pre-definidas da linguagem C-:
 *   int input(void)
 *   void output(int x) */
void inicializarTabela(void)
{
    int i;
    Simbolo *funcInput;
    Simbolo *funcOutput;

    for (i = 0; i < TAM_TABELA; i++) {
        tabela[i] = NULL;
    }

    funcInput = inserirSimbolo("input", "global", SIMB_FUNCAO, TIPO_INT, 0);
    if (funcInput != NULL) {
        funcInput->numParams = 0;
    }

    funcOutput = inserirSimbolo("output", "global", SIMB_FUNCAO, TIPO_VOID, 0);
    if (funcOutput != NULL) {
        funcOutput->numParams = 1;
        funcOutput->paramEhVetor[0] = 0;
    }
}

void adicionarLinha(Simbolo *simb, int linha)
{
    NoLinha *atual;
    NoLinha *novo;

    if (simb == NULL || linha <= 0) {
        return;
    }

    if (simb->linhas == NULL) {
        novo = (NoLinha *)malloc(sizeof(NoLinha));
        if (novo == NULL) {
            fprintf(stderr, "Erro de memoria ao alocar NoLinha.\n");
            exit(1);
        }
        novo->numLinha = linha;
        novo->prox = NULL;
        simb->linhas = novo;
        return;
    }

    // Percorre ate o final e evita duplicar a mesma linha consecutiva
    atual = simb->linhas;
    while (atual->prox != NULL) {
        if (atual->numLinha == linha) {
            return;
        }
        atual = atual->prox;
    }
    if (atual->numLinha == linha) {
        return;
    }

    novo = (NoLinha *)malloc(sizeof(NoLinha));
    if (novo == NULL) {
        fprintf(stderr, "Erro de memoria ao alocar NoLinha.\n");
        exit(1);
    }
    novo->numLinha = linha;
    novo->prox = NULL;
    atual->prox = novo;
}

Simbolo *inserirSimbolo(const char *nome, const char *escopo, CategoriaSimbolo categoria, TipoDado tipoDado, int linha)
{
    unsigned int idx;
    Simbolo *novo;
    int i;

    novo = (Simbolo *)malloc(sizeof(Simbolo));
    if (novo == NULL) {
        fprintf(stderr, "Erro de memoria ao alocar Simbolo.\n");
        exit(1);
    }

    snprintf(novo->nome, TAM_NOME, "%s", nome);
    snprintf(novo->escopo, TAM_ESCOPO, "%s", escopo);
    novo->categoria = categoria;
    novo->tipoDado = tipoDado;
    novo->numParams = 0;
    for (i = 0; i < MAX_PARAMS; i++) {
        novo->paramEhVetor[i] = 0;
    }
    novo->linhas = NULL;

    if (linha > 0) {
        adicionarLinha(novo, linha);
    }

    idx = calcularHash(nome, escopo);
    novo->prox = tabela[idx];
    tabela[idx] = novo;

    return novo;
}

// Busca estritamente no escopo informado (usado para detectar redeclaracoes)
Simbolo *buscarNoEscopo(const char *nome, const char *escopo)
{
    unsigned int idx = calcularHash(nome, escopo);
    Simbolo *atual = tabela[idx];

    while (atual != NULL) {
        if (strcmp(atual->nome, nome) == 0 && strcmp(atual->escopo, escopo) == 0) {
            return atual;
        }
        atual = atual->prox;
    }

    return NULL;
}

// Busca no escopo atual; se nao encontrar, tenta no escopo global
Simbolo *buscarSimbolo(const char *nome, const char *escopo)
{
    Simbolo *encontrado = buscarNoEscopo(nome, escopo);

    if (encontrado != NULL) {
        return encontrado;
    }

    if (strcmp(escopo, "global") != 0) {
        return buscarNoEscopo(nome, "global");
    }

    return NULL;
}

static const char *nomeCategoria(CategoriaSimbolo cat)
{
    switch (cat) {
        case SIMB_VAR:    return "variavel";
        case SIMB_VETOR:  return "vetor";
        case SIMB_FUNCAO: return "funcao";
        default:          return "desconhecido";
    }
}

static const char *nomeTipo(TipoDado tipo)
{
    return (tipo == TIPO_INT) ? "int" : "void";
}

void imprimirTabelaSimbolos(void)
{
    int i;
    Simbolo *atual;
    NoLinha *l;

    printf("\n==================== TABELA DE SIMBOLOS ====================\n");
    printf("%-16s %-14s %-12s %-8s %s\n", "Nome", "Escopo", "Categoria", "Tipo", "Linhas");
    printf("------------------------------------------------------------\n");

    for (i = 0; i < TAM_TABELA; i++) {
        atual = tabela[i];
        while (atual != NULL) {
            printf("%-16s %-14s %-12s %-8s ",
                   atual->nome,
                   atual->escopo,
                   nomeCategoria(atual->categoria),
                   nomeTipo(atual->tipoDado));

            l = atual->linhas;
            if (l == NULL) {
                printf("(pre-definida)");
            } else {
                while (l != NULL) {
                    printf("%d", l->numLinha);
                    if (l->prox != NULL) {
                        printf(", ");
                    }
                    l = l->prox;
                }
            }
            printf("\n");
            atual = atual->prox;
        }
    }
    printf("============================================================\n");
}

void liberarTabelaSimbolos(void)
{
    int i;
    Simbolo *atual;
    Simbolo *proxSimb;
    NoLinha *l;
    NoLinha *proxLinha;

    for (i = 0; i < TAM_TABELA; i++) {
        atual = tabela[i];
        while (atual != NULL) {
            proxSimb = atual->prox;

            l = atual->linhas;
            while (l != NULL) {
                proxLinha = l->prox;
                free(l);
                l = proxLinha;
            }

            free(atual);
            atual = proxSimb;
        }
        tabela[i] = NULL;
    }
}