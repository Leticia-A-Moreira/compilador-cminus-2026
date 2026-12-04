/* ==============================================================================
 * symtab.c - Tabela de Simbolos com escopos hierarquicos
 * ============================================================================== */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "symtab.h"

static Simbolo *tabela[TAM_TABELA];
static Escopo *listaEscopos = NULL;
static Escopo *ultimoEscopo = NULL;
static Escopo *escopoGlobal = NULL;

static void erroMemoria(const char *mensagem)
{
    fprintf(stderr, "%s\n", mensagem);
    exit(1);
}

/* O id torna o hash independente do texto do nome do escopo. */
static unsigned int calcularHash(const char *nome, const Escopo *escopo)
{
    unsigned int hash = 0;
    int i;
    int id = (escopo != NULL) ? escopo->id : 0;

    for (i = 0; nome[i] != '\0'; i++)
        hash = (hash * 31u + (unsigned char)nome[i]) % TAM_TABELA;

    hash = (hash * 31u + (unsigned int)id) % TAM_TABELA;
    return hash;
}

static const char *nomeCategoria(CategoriaSimbolo categoria)
{
    switch (categoria)
    {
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

Escopo *criarEscopo(Escopo *pai, const char *nome)
{
    Escopo *novo = (Escopo *)calloc(1, sizeof(Escopo));
    if (novo == NULL)
        erroMemoria("Erro de memoria ao alocar escopo.");

    novo->id = (ultimoEscopo == NULL) ? 0 : ultimoEscopo->id + 1;
    novo->pai = pai;
    snprintf(novo->nome, TAM_NOME, "%s", nome != NULL ? nome : "bloco");

    if (listaEscopos == NULL)
        listaEscopos = novo;
    else
        ultimoEscopo->proximo = novo;
    ultimoEscopo = novo;

    if (pai == NULL && escopoGlobal == NULL)
        escopoGlobal = novo;

    return novo;
}

Escopo *obterEscopoGlobal(void)
{
    return escopoGlobal;
}

void inicializarTabela(void)
{
    int i;
    Simbolo *funcInput;
    Simbolo *funcOutput;

    for (i = 0; i < TAM_TABELA; i++)
        tabela[i] = NULL;

    listaEscopos = NULL;
    ultimoEscopo = NULL;
    escopoGlobal = criarEscopo(NULL, "global");

    /* Funcoes pre-definidas da linguagem C-:
     * int input(void) e void output(int). */
    funcInput = inserirSimbolo("input", escopoGlobal, SIMB_FUNCAO,
                               TIPO_INT, 0);
    if (funcInput != NULL)
        funcInput->numParams = 0;

    funcOutput = inserirSimbolo("output", escopoGlobal, SIMB_FUNCAO,
                                TIPO_VOID, 0);
    if (funcOutput != NULL)
    {
        funcOutput->numParams = 1;
        funcOutput->paramEhVetor[0] = 0;
    }
}

void adicionarLinha(Simbolo *simb, int linha)
{
    NoLinha *atual;
    NoLinha *novo;

    if (simb == NULL || linha <= 0)
        return;

    for (atual = simb->linhas; atual != NULL; atual = atual->prox)
    {
        if (atual->numLinha == linha)
            return;
    }

    novo = (NoLinha *)malloc(sizeof(NoLinha));
    if (novo == NULL)
        erroMemoria("Erro de memoria ao alocar linha de simbolo.");

    novo->numLinha = linha;
    novo->prox = NULL;

    if (simb->linhas == NULL)
        simb->linhas = novo;
    else
    {
        atual = simb->linhas;
        while (atual->prox != NULL)
            atual = atual->prox;
        atual->prox = novo;
    }
}

Simbolo *buscarNoEscopo(const char *nome, const Escopo *escopo)
{
    unsigned int indice;
    Simbolo *atual;

    if (nome == NULL || escopo == NULL)
        return NULL;

    indice = calcularHash(nome, escopo);
    for (atual = tabela[indice]; atual != NULL; atual = atual->prox)
    {
        if (atual->escopo == escopo && strcmp(atual->nome, nome) == 0)
            return atual;
    }

    return NULL;
}

Simbolo *buscarSimbolo(const char *nome, const Escopo *escopo)
{
    const Escopo *atual;

    for (atual = escopo; atual != NULL; atual = atual->pai)
    {
        Simbolo *encontrado = buscarNoEscopo(nome, atual);
        if (encontrado != NULL)
            return encontrado;
    }

    return NULL;
}

Simbolo *inserirSimbolo(const char *nome, Escopo *escopo,
                        CategoriaSimbolo categoria, TipoDado tipoDado,
                        int linha)
{
    unsigned int indice;
    Simbolo *novo;
    int i;

    if (nome == NULL || escopo == NULL)
        return NULL;

    if (buscarNoEscopo(nome, escopo) != NULL)
        return NULL;

    novo = (Simbolo *)calloc(1, sizeof(Simbolo));
    if (novo == NULL)
        erroMemoria("Erro de memoria ao alocar simbolo.");

    snprintf(novo->nome, TAM_NOME, "%s", nome);
    novo->escopo = escopo;
    novo->categoria = categoria;
    novo->tipoDado = tipoDado;
    novo->numParams = 0;
    for (i = 0; i < MAX_PARAMS; i++)
        novo->paramEhVetor[i] = 0;

    if (linha > 0)
        adicionarLinha(novo, linha);

    indice = calcularHash(nome, escopo);
    novo->prox = tabela[indice];
    tabela[indice] = novo;

    return novo;
}

void imprimirTabelaSimbolos(void)
{
    int i;
    Simbolo *atual;
    NoLinha *linha;

    printf("\n==================== TABELA DE SIMBOLOS ====================\n");
    printf("%-16s %-20s %-12s %-8s %s\n",
           "Nome", "Escopo", "Categoria", "Tipo", "Linhas");
    printf("------------------------------------------------------------\n");

    for (i = 0; i < TAM_TABELA; i++)
    {
        for (atual = tabela[i]; atual != NULL; atual = atual->prox)
        {
            printf("%-16s %-20s %-12s %-8s ",
                   atual->nome,
                   atual->escopo != NULL ? atual->escopo->nome : "?",
                   nomeCategoria(atual->categoria),
                   nomeTipo(atual->tipoDado));

            linha = atual->linhas;
            if (linha == NULL)
                printf("(pre-definida)");
            else
            {
                while (linha != NULL)
                {
                    printf("%d", linha->numLinha);
                    if (linha->prox != NULL)
                        printf(", ");
                    linha = linha->prox;
                }
            }
            printf("\n");
        }
    }

    printf("============================================================\n");
}

void liberarEscopos(void)
{
    Escopo *atual = listaEscopos;

    while (atual != NULL)
    {
        Escopo *proximo = atual->proximo;
        free(atual);
        atual = proximo;
    }

    listaEscopos = NULL;
    ultimoEscopo = NULL;
    escopoGlobal = NULL;
}

void liberarTabelaSimbolos(void)
{
    int i;

    for (i = 0; i < TAM_TABELA; i++)
    {
        Simbolo *atual = tabela[i];
        while (atual != NULL)
        {
            Simbolo *proximo = atual->prox;
            NoLinha *linha = atual->linhas;

            while (linha != NULL)
            {
                NoLinha *proximaLinha = linha->prox;
                free(linha);
                linha = proximaLinha;
            }

            free(atual);
            atual = proximo;
        }
        tabela[i] = NULL;
    }

    liberarEscopos();
}
