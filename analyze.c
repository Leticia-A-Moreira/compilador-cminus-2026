/* ==============================================================================
 * analyze.c - Implementacao do Analisador Semantico da linguagem C-
 * ============================================================================== */

#include <stdio.h>
#include <string.h>
#include "analyze.h"
#include "symtab.h"

/* Pilha de escopos. O indice 0 e sempre "global"; o indice 1 e a funcao em
 * analise (parametros e variaveis do corpo); os seguintes sao blocos { }
 * aninhados, nomeados "funcao.N" (N = ordem do bloco dentro do escopo pai).
 * Ex.: main, main.1, main.1.1, main.2 */
#define MAX_PROFUNDIDADE 64

static char pilhaEscopos[MAX_PROFUNDIDADE][TAM_NOME];
static int contadorBlocos[MAX_PROFUNDIDADE]; // blocos ja abertos diretamente em cada nivel
static int topoEscopo;                       // indice do escopo atual na pilha

static TipoDado tipoRetornoAtual;
static int totalErros;

// Prototipos internos para recursao mutua
static void analisarLista(NoAST *no);
static void analisarDeclaracao(NoAST *no);
static void analisarComando(NoAST *no);
static TipoDado analisarExpressao(NoAST *no);

// Nome do escopo mais interno (onde novas declaracoes sao inseridas)
static const char *escopoCorrente(void)
{
    return pilhaEscopos[topoEscopo];
}

// Entra no escopo de uma funcao (parametros + corpo compartilham este escopo)
static void abrirEscopoFuncao(const char *nomeFuncao)
{
    topoEscopo = 1;
    snprintf(pilhaEscopos[topoEscopo], TAM_NOME, "%s", nomeFuncao);
    contadorBlocos[topoEscopo] = 0;
}

// Entra em um bloco { } aninhado: cria o escopo filho do escopo atual
static void abrirEscopoBloco(void)
{
    int pai = topoEscopo;
    char nome[TAM_NOME];

    if (pai + 1 >= MAX_PROFUNDIDADE) {
        fprintf(stderr, "Aviso: blocos aninhados demais; escopo nao aberto.\n");
        return;
    }

    contadorBlocos[pai]++;
    topoEscopo++;
    // %.50s limita o nome do pai, garantindo que "pai.N" caiba em TAM_NOME
    snprintf(nome, TAM_NOME, "%.50s.%d", pilhaEscopos[pai], contadorBlocos[pai]);
    snprintf(pilhaEscopos[topoEscopo], TAM_NOME, "%s", nome);
    contadorBlocos[topoEscopo] = 0;
}

// Sai do escopo atual, voltando ao escopo pai
static void fecharEscopo(void)
{
    if (topoEscopo > 0) {
        topoEscopo--;
    }
}

// Busca um nome visivel a partir do escopo atual: do mais interno para o mais
// externo, ate o global. O primeiro encontrado "esconde" os demais.
static Simbolo *buscarVisivel(const char *nome)
{
    int i;
    Simbolo *simb;

    for (i = topoEscopo; i >= 0; i--) {
        simb = buscarNoEscopo(nome, pilhaEscopos[i]);
        if (simb != NULL) {
            return simb;
        }
    }
    return NULL;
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
            existente = buscarNoEscopo(no->nome, escopoCorrente());
            if (existente != NULL) {
                registrarErro(no->nome, "identificador ja declarado neste escopo", no->numLinha);
                return;
            }
            inserirSimbolo(no->nome,
                           escopoCorrente(),
                           (no->subtipo.decl == DECL_VETOR) ? SIMB_VETOR : SIMB_VAR,
                           no->tipoDado,
                           no->numLinha);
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
            abrirEscopoFuncao(no->nome);
            tipoRetornoAtual = no->tipoDado;

            // Analisa os parametros e, em seguida, o corpo. O bloco mais externo
            // da funcao NAO abre um escopo novo: seus nomes ficam no mesmo escopo
            // dos parametros (assim "int f(int a) { int a; }" e duplicacao).
            analisarLista(no->filhos[0]);
            if (no->filhos[1] != NULL) {
                analisarLista(no->filhos[1]->filhos[0]); // declaracoes locais
                analisarLista(no->filhos[1]->filhos[1]); // comandos
            }

            topoEscopo = 0; // volta ao escopo global
            tipoRetornoAtual = TIPO_VOID;
            break;

        case DECL_PARAM_VAR:
        case DECL_PARAM_VETOR:
            if (no->tipoDado == TIPO_VOID) {
                registrarErro(no->nome, "parametro nao pode ser do tipo void", no->numLinha);
                return;
            }
            existente = buscarNoEscopo(no->nome, escopoCorrente());
            if (existente != NULL) {
                registrarErro(no->nome, "parametro duplicado na funcao", no->numLinha);
                return;
            }
            inserirSimbolo(no->nome,
                           escopoCorrente(),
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
        case CMD_BLOCO:
            // Bloco aninhado: tem escopo proprio, que termina no '}'
            abrirEscopoBloco();
            analisarLista(no->filhos[0]);
            analisarLista(no->filhos[1]);
            fecharEscopo();
            break;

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
    snprintf(pilhaEscopos[0], TAM_NOME, "global");
    topoEscopo = 0;
    contadorBlocos[0] = 0;
    tipoRetornoAtual = TIPO_VOID;
    totalErros = 0;

    inicializarTabela();
    analisarLista(raiz);
    verificarMain(raiz);

    return totalErros;
}