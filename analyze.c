/* ==============================================================================
 * analyze.c - Implementacao do Analisador Semantico da linguagem C-
 * ============================================================================== */

#include <stdio.h>
#include <string.h>
#include "analyze.h"
#include "symtab.h"

#define MAX_PROFUNDIDADE 64

static char escopoAtual[TAM_ESCOPO];                 
static char pilhaEscopos[MAX_PROFUNDIDADE][TAM_ESCOPO];
static int  topoPilha;
static int  contadorBlocos;
static char nomeFuncaoAtual[TAM_NOME];
static TipoDado tipoRetornoAtual;
static int totalErros;

// Prototipos internos para recursao mutua
static void analisarLista(NoAST *no);
static void analisarDeclaracao(NoAST *no);
static void analisarComando(NoAST *no);
static TipoDado analisarExpressao(NoAST *no);

/* Empilha um escopo novo e o torna o atual. */
static void entrarEscopo(const char *nome)
{
    if (topoPilha + 1 < MAX_PROFUNDIDADE) {
        topoPilha++;
    }
    snprintf(pilhaEscopos[topoPilha], TAM_ESCOPO, "%s", nome);
    snprintf(escopoAtual, TAM_ESCOPO, "%s", nome);
}

/* Desempilha o escopo atual (os simbolos continuam na tabela p/ impressao). */
static void sairEscopo(void)
{
    if (topoPilha > 0) {
        topoPilha--;
    }
    snprintf(escopoAtual, TAM_ESCOPO, "%s", pilhaEscopos[topoPilha]);
}

/* Busca um nome do escopo mais interno para o mais externo (ate "global"). */
static Simbolo *buscarVisivel(const char *nome)
{
    int i;
    Simbolo *s;

    for (i = topoPilha; i >= 0; i--) {
        s = buscarNoEscopo(nome, pilhaEscopos[i]);
        if (s != NULL) {
            return s;
        }
    }
    return NULL;
}

static void definirAlias(NoAST *no, const Simbolo *simb)
{
    const char *ponto = strchr(simb->escopo, '.');

    if (ponto != NULL) {
        snprintf(no->alias, TAM_ALIAS, "%s.%s", simb->nome, ponto + 1);
    } else {
        no->alias[0] = '\0';
    }
}

// Imprime erro semantico no formato padronizado e contabiliza
static void registrarErro(const char *identificador, const char *motivo, int linha)
{
    (void)motivo;
    printf("ERRO SEMANTICO: identificador \"%s\" - LINHA: %d\n", identificador, linha);
    totalErros++;
}

static void analisarDeclaracao(NoAST *no)
{
    Simbolo *existente;
    Simbolo *funcSimb;
    NoAST *param;
    int idxParam;

    switch (no->subtipo.decl) {
        case DECL_VAR:
        case DECL_VETOR:
            if (no->tipoDado == TIPO_VOID) {
                registrarErro(no->nome, "variavel nao pode ser declarada como void", no->numLinha);
                return;
            }
            existente = buscarNoEscopo(no->nome, escopoAtual);
            if (existente != NULL) {
                registrarErro(no->nome, "identificador ja declarado neste escopo", no->numLinha);
                return;
            }
            existente = inserirSimbolo(no->nome,
                                       escopoAtual,
                                       (no->subtipo.decl == DECL_VETOR) ? SIMB_VETOR : SIMB_VAR,
                                       no->tipoDado,
                                       no->numLinha);
            definirAlias(no, existente);
            break;

        case DECL_FUNCAO:
            existente = buscarNoEscopo(no->nome, "global");
            if (existente != NULL) {
                registrarErro(no->nome, "funcao ou identificador global ja declarado", no->numLinha);
                return;
            }

            funcSimb = inserirSimbolo(no->nome, "global", SIMB_FUNCAO, no->tipoDado, no->numLinha);

            // Registra a assinatura (quantidade e tipo de cada parametro) na funcao
            idxParam = 0;
            param = no->filhos[0];
            while (param != NULL && idxParam < MAX_PARAMS) {
                funcSimb->paramEhVetor[idxParam] = (param->subtipo.decl == DECL_PARAM_VETOR) ? 1 : 0;
                idxParam++;
                param = param->irmao;
            }
            funcSimb->numParams = idxParam;

            // Entra no escopo da funcao
            snprintf(nomeFuncaoAtual, TAM_NOME, "%s", no->nome);
            contadorBlocos = 0;
            entrarEscopo(no->nome);
            tipoRetornoAtual = no->tipoDado;

            analisarLista(no->filhos[0]);
            if (no->filhos[1] != NULL) {
                analisarLista(no->filhos[1]->filhos[0]);
                analisarLista(no->filhos[1]->filhos[1]);
            }

            sairEscopo();
            tipoRetornoAtual = TIPO_VOID;
            break;

        case DECL_PARAM_VAR:
        case DECL_PARAM_VETOR:
            if (no->tipoDado == TIPO_VOID) {
                registrarErro(no->nome, "parametro nao pode ser do tipo void", no->numLinha);
                return;
            }
            existente = buscarNoEscopo(no->nome, escopoAtual);
            if (existente != NULL) {
                registrarErro(no->nome, "parametro duplicado na funcao", no->numLinha);
                return;
            }
            inserirSimbolo(no->nome,
                           escopoAtual,
                           (no->subtipo.decl == DECL_PARAM_VETOR) ? SIMB_VETOR : SIMB_VAR,
                           no->tipoDado,
                           no->numLinha);
            break;
    }
}

static void analisarComando(NoAST *no)
{
    TipoDado tipoCond;
    TipoDado tipoRet;

    switch (no->subtipo.cmd) {
        case CMD_BLOCO: {
            char nomeBloco[TAM_ESCOPO];

            contadorBlocos++;
            snprintf(nomeBloco, TAM_ESCOPO, "%s.%d", nomeFuncaoAtual, contadorBlocos);
            entrarEscopo(nomeBloco);
            analisarLista(no->filhos[0]);
            analisarLista(no->filhos[1]);
            sairEscopo();
            break;
        }

        case CMD_IF:
            tipoCond = analisarExpressao(no->filhos[0]);
            if (tipoCond != TIPO_INT) {
                registrarErro("if", "condicao deve resultar em inteiro", no->numLinha);
            }
            analisarLista(no->filhos[1]); // bloco then
            analisarLista(no->filhos[2]); // bloco else (se existir)
            break;

        case CMD_WHILE:
            tipoCond = analisarExpressao(no->filhos[0]);
            if (tipoCond != TIPO_INT) {
                registrarErro("while", "condicao deve resultar em inteiro", no->numLinha);
            }
            analisarLista(no->filhos[1]);
            break;

        case CMD_RETURN:
            if (tipoRetornoAtual == TIPO_VOID) {
                if (no->filhos[0] != NULL) {
                    analisarExpressao(no->filhos[0]);
                    registrarErro("return", "funcao void nao pode retornar valor", no->numLinha);
                }
            } else {
                if (no->filhos[0] == NULL) {
                    registrarErro("return", "funcao int deve retornar um valor inteiro", no->numLinha);
                } else {
                    tipoRet = analisarExpressao(no->filhos[0]);
                    if (tipoRet != TIPO_INT) {
                        registrarErro("return", "expressao de retorno deve ser inteira", no->numLinha);
                    }
                }
            }
            break;
    }
}

static TipoDado analisarExpressao(NoAST *no)
{
    Simbolo *simb;
    TipoDado tipoEsq;
    TipoDado tipoDir;
    TipoDado tipoIndice;
    NoAST *arg;
    int i;

    if (no == NULL) {
        return TIPO_VOID;
    }

    switch (no->subtipo.exp) {
        case EXP_NUM:
            return TIPO_INT;

        case EXP_VAR:
            simb = buscarVisivel(no->nome);
            if (simb == NULL) {
                registrarErro(no->nome, "variavel nao declarada", no->numLinha);
                return TIPO_INT;
            }
            definirAlias(no, simb);
            if (simb->categoria == SIMB_FUNCAO) {
                registrarErro(no->nome, "funcao usada como variavel", no->numLinha);
                return TIPO_VOID;
            }
            if (simb->categoria == SIMB_VETOR) {
                registrarErro(no->nome, "vetor usado sem indice fora de passagem de parametro", no->numLinha);
                return TIPO_INT;
            }
            adicionarLinha(simb, no->numLinha);
            return simb->tipoDado;

        case EXP_VETOR:
            simb = buscarVisivel(no->nome);
            if (simb == NULL) {
                registrarErro(no->nome, "vetor nao declarado", no->numLinha);
            } else if (simb->categoria != SIMB_VETOR) {
                registrarErro(no->nome, "identificador nao e um vetor", no->numLinha);
            } else {
                definirAlias(no, simb);
                adicionarLinha(simb, no->numLinha);
            }

            tipoIndice = analisarExpressao(no->filhos[0]);
            if (tipoIndice != TIPO_INT) {
                registrarErro(no->nome, "indice de vetor deve ser inteiro", no->numLinha);
            }
            return TIPO_INT;

        case EXP_OP:
            tipoEsq = analisarExpressao(no->filhos[0]);
            tipoDir = analisarExpressao(no->filhos[1]);
            if (tipoEsq != TIPO_INT || tipoDir != TIPO_INT) {
                registrarErro("operacao", "operandos devem ser do tipo int", no->numLinha);
            }
            return TIPO_INT;

        case EXP_ATRIBUICAO:
            tipoEsq = analisarExpressao(no->filhos[0]);
            tipoDir = analisarExpressao(no->filhos[1]);
            if (tipoEsq != TIPO_INT || tipoDir != TIPO_INT) {
                registrarErro("=", "atribuicao invalida: ambos os lados devem ser int", no->numLinha);
            }
            return TIPO_INT;

        case EXP_CHAMADA:
            simb = buscarSimbolo(no->nome, "global");
            if (simb == NULL) {
                registrarErro(no->nome, "funcao nao declarada", no->numLinha);
                return TIPO_INT;
            }
            if (simb->categoria != SIMB_FUNCAO) {
                registrarErro(no->nome, "identificador nao e uma funcao", no->numLinha);
                return TIPO_INT;
            }

            adicionarLinha(simb, no->numLinha);

            // Valida quantidade e tipos dos argumentos
            arg = no->filhos[0];
            i = 0;
            while (arg != NULL) {
                if (i < simb->numParams && simb->paramEhVetor[i] == 1) {
                    if (arg->categoria == NO_EXPRESSAO && arg->subtipo.exp == EXP_VAR) {
                        Simbolo *argSimb = buscarVisivel(arg->nome);
                        if (argSimb == NULL) {
                            registrarErro(arg->nome, "vetor nao declarado na chamada", arg->numLinha);
                        } else if (argSimb->categoria != SIMB_VETOR) {
                            registrarErro(arg->nome, "parametro espera um vetor", arg->numLinha);
                        } else {
                            definirAlias(arg, argSimb);
                            adicionarLinha(argSimb, arg->numLinha);
                        }
                    } else {
                        registrarErro(no->nome, "argumento deve ser um vetor", arg->numLinha);
                    }
                } else {
                    TipoDado tipoArg = analisarExpressao(arg);
                    if (tipoArg != TIPO_INT) {
                        registrarErro(no->nome, "argumento com tipo incompativel (esperado int)", arg->numLinha);
                    }
                }
                i++;
                arg = arg->irmao;
            }

            if (i != simb->numParams) {
                registrarErro(no->nome, "numero incorreto de argumentos na chamada", no->numLinha);
            }

            return simb->tipoDado;
    }

    return TIPO_VOID;
}

static void analisarLista(NoAST *no)
{
    while (no != NULL) {
        switch (no->categoria) {
            case NO_DECLARACAO:
                analisarDeclaracao(no);
                break;
            case NO_COMANDO:
                analisarComando(no);
                break;
            case NO_EXPRESSAO:
                analisarExpressao(no);
                break;
        }
        no = no->irmao;
    }
}

// Verifica a regra do Apendice A: 
// a ultima declaracao do programa deve ser void main(void)
static void verificarMain(NoAST *raiz)
{
    NoAST *ultimo = raiz;

    if (raiz == NULL) {
        registrarErro("main", "programa vazio sem funcao main", 0);
        return;
    }

    while (ultimo->irmao != NULL) {
        ultimo = ultimo->irmao;
    }

    if (ultimo->categoria != NO_DECLARACAO ||
        ultimo->subtipo.decl != DECL_FUNCAO ||
        strcmp(ultimo->nome, "main") != 0 ||
        ultimo->tipoDado != TIPO_VOID ||
        ultimo->filhos[0] != NULL) {
        registrarErro("main", "a ultima declaracao do programa deve ser 'void main(void)'", ultimo->numLinha);
    }
}

int analisarSemantica(NoAST *raiz)
{
    snprintf(escopoAtual, TAM_ESCOPO, "global");
    snprintf(pilhaEscopos[0], TAM_ESCOPO, "global");
    topoPilha = 0;
    contadorBlocos = 0;
    nomeFuncaoAtual[0] = '\0';
    tipoRetornoAtual = TIPO_VOID;
    totalErros = 0;

    inicializarTabela();
    analisarLista(raiz);
    verificarMain(raiz);

    return totalErros;
}