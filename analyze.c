/* ==============================================================================
 * analyze.c - Analise semantica da linguagem C-
 *
 * A analise usa escopos hierarquicos. O corpo externo de uma funcao compartilha
 * o escopo dos parametros; cada bloco interno cria um escopo filho.
 * ============================================================================== */

#include <stdio.h>
#include <string.h>
#include "analyze.h"
#include "symtab.h"

static Escopo *escopoAtual;
static TipoDado tipoRetornoAtual;
static int totalErros;

static void analisarLista(NoAST *no);
static void analisarDeclaracao(NoAST *no);
static void analisarComando(NoAST *no);
static TipoDado analisarExpressao(NoAST *no);
static void analisarBloco(NoAST *bloco, int criarNovoEscopo);

static void registrarErro(const char *identificador, const char *motivo, int linha)
{
    (void)motivo;
    printf("ERRO SEMANTICO: identificador \"%s\" - LINHA: %d\n",
           identificador, linha);
    totalErros++;
}

static void analisarDeclaracao(NoAST *no)
{
    Simbolo *existente;
    Simbolo *funcSimb;
    NoAST *param;
    int idxParam;
    Escopo *escopoAnterior;
    TipoDado tipoRetornoAnterior;

    if (no == NULL)
        return;

    switch (no->subtipo.decl)
    {
        case DECL_VAR:
        case DECL_VETOR:
            if (no->tipoDado == TIPO_VOID)
            {
                registrarErro(no->nome, "variavel nao pode ser declarada como void",
                              no->numLinha);
                return;
            }

            existente = buscarNoEscopo(no->nome, escopoAtual);
            if (existente != NULL)
            {
                registrarErro(no->nome, "identificador ja declarado neste escopo",
                              no->numLinha);
                return;
            }

            inserirSimbolo(no->nome, escopoAtual,
                           no->subtipo.decl == DECL_VETOR ? SIMB_VETOR : SIMB_VAR,
                           no->tipoDado, no->numLinha);
            break;

        case DECL_FUNCAO:
            existente = buscarNoEscopo(no->nome, obterEscopoGlobal());
            if (existente != NULL)
            {
                registrarErro(no->nome,
                              "funcao ou identificador global ja declarado",
                              no->numLinha);
                return;
            }

            funcSimb = inserirSimbolo(no->nome, obterEscopoGlobal(), SIMB_FUNCAO,
                                      no->tipoDado, no->numLinha);
            if (funcSimb == NULL)
                return;

            idxParam = 0;
            for (param = no->filhos[0]; param != NULL && idxParam < MAX_PARAMS;
                 param = param->irmao)
            {
                funcSimb->paramEhVetor[idxParam] =
                    (param->subtipo.decl == DECL_PARAM_VETOR) ? 1 : 0;
                idxParam++;
            }
            funcSimb->numParams = idxParam;

            escopoAnterior = escopoAtual;
            tipoRetornoAnterior = tipoRetornoAtual;
            escopoAtual = criarEscopo(obterEscopoGlobal(), no->nome);
            tipoRetornoAtual = no->tipoDado;

            /* Parametros e declaracoes do corpo externo ficam no mesmo escopo. */
            analisarLista(no->filhos[0]);
            analisarBloco(no->filhos[1], 0);

            escopoAtual = escopoAnterior;
            tipoRetornoAtual = tipoRetornoAnterior;
            break;

        case DECL_PARAM_VAR:
        case DECL_PARAM_VETOR:
            if (no->tipoDado == TIPO_VOID)
            {
                registrarErro(no->nome,
                              "parametro nao pode ser do tipo void",
                              no->numLinha);
                return;
            }

            existente = buscarNoEscopo(no->nome, escopoAtual);
            if (existente != NULL)
            {
                registrarErro(no->nome, "parametro duplicado na funcao",
                              no->numLinha);
                return;
            }

            inserirSimbolo(no->nome, escopoAtual,
                           no->subtipo.decl == DECL_PARAM_VETOR ? SIMB_VETOR : SIMB_VAR,
                           no->tipoDado, no->numLinha);
            break;
    }
}

static void analisarBloco(NoAST *bloco, int criarNovoEscopo)
{
    Escopo *escopoAnterior = escopoAtual;
    NoAST *no;

    if (bloco == NULL)
        return;

    if (criarNovoEscopo)
    {
        char nomeEscopo[TAM_NOME];
        snprintf(nomeEscopo, TAM_NOME, "bloco-linha-%d", bloco->numLinha);
        escopoAtual = criarEscopo(escopoAnterior, nomeEscopo);
    }

    for (no = bloco->filhos[0]; no != NULL; no = no->irmao)
        analisarDeclaracao(no);

    for (no = bloco->filhos[1]; no != NULL; no = no->irmao)
        analisarComando(no);

    if (criarNovoEscopo)
        escopoAtual = escopoAnterior;
}

static void analisarComando(NoAST *no)
{
    TipoDado tipoCond;
    TipoDado tipoRet;

    if (no == NULL)
        return;

    switch (no->subtipo.cmd)
    {
        case CMD_BLOCO:
            analisarBloco(no, 1);
            break;

        case CMD_IF:
            tipoCond = analisarExpressao(no->filhos[0]);
            if (tipoCond != TIPO_INT)
                registrarErro("if", "condicao deve resultar em inteiro", no->numLinha);
            analisarComando(no->filhos[1]);
            analisarComando(no->filhos[2]);
            break;

        case CMD_WHILE:
            tipoCond = analisarExpressao(no->filhos[0]);
            if (tipoCond != TIPO_INT)
                registrarErro("while", "condicao deve resultar em inteiro", no->numLinha);
            analisarComando(no->filhos[1]);
            break;

        case CMD_RETURN:
            if (tipoRetornoAtual == TIPO_VOID)
            {
                if (no->filhos[0] != NULL)
                {
                    analisarExpressao(no->filhos[0]);
                    registrarErro("return", "funcao void nao pode retornar valor",
                                  no->numLinha);
                }
            }
            else if (no->filhos[0] == NULL)
            {
                registrarErro("return", "funcao int deve retornar um valor inteiro",
                              no->numLinha);
            }
            else
            {
                tipoRet = analisarExpressao(no->filhos[0]);
                if (tipoRet != TIPO_INT)
                    registrarErro("return", "expressao de retorno deve ser inteira",
                                  no->numLinha);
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

    if (no == NULL)
        return TIPO_VOID;

    switch (no->subtipo.exp)
    {
        case EXP_NUM:
            return TIPO_INT;

        case EXP_VAR:
            simb = buscarSimbolo(no->nome, escopoAtual);
            if (simb == NULL)
            {
                registrarErro(no->nome, "variavel nao declarada", no->numLinha);
                return TIPO_INT;
            }
            if (simb->categoria == SIMB_FUNCAO)
            {
                registrarErro(no->nome, "funcao usada como variavel", no->numLinha);
                return TIPO_VOID;
            }
            if (simb->categoria == SIMB_VETOR)
            {
                registrarErro(no->nome,
                              "vetor usado sem indice fora de passagem de parametro",
                              no->numLinha);
                return TIPO_INT;
            }
            adicionarLinha(simb, no->numLinha);
            return simb->tipoDado;

        case EXP_VETOR:
            simb = buscarSimbolo(no->nome, escopoAtual);
            if (simb == NULL)
                registrarErro(no->nome, "vetor nao declarado", no->numLinha);
            else if (simb->categoria != SIMB_VETOR)
                registrarErro(no->nome, "identificador nao e um vetor", no->numLinha);
            else
                adicionarLinha(simb, no->numLinha);

            tipoIndice = analisarExpressao(no->filhos[0]);
            if (tipoIndice != TIPO_INT)
                registrarErro(no->nome, "indice de vetor deve ser inteiro", no->numLinha);
            return TIPO_INT;

        case EXP_OP:
            tipoEsq = analisarExpressao(no->filhos[0]);
            tipoDir = analisarExpressao(no->filhos[1]);
            if (tipoEsq != TIPO_INT || tipoDir != TIPO_INT)
                registrarErro("operacao", "operandos devem ser do tipo int", no->numLinha);
            return TIPO_INT;

        case EXP_ATRIBUICAO:
            tipoEsq = analisarExpressao(no->filhos[0]);
            tipoDir = analisarExpressao(no->filhos[1]);
            if (tipoEsq != TIPO_INT || tipoDir != TIPO_INT)
                registrarErro("=", "atribuicao invalida: ambos os lados devem ser int",
                              no->numLinha);
            return TIPO_INT;

        case EXP_CHAMADA:
            simb = buscarSimbolo(no->nome, escopoAtual);
            if (simb == NULL)
            {
                registrarErro(no->nome, "funcao nao declarada", no->numLinha);
                return TIPO_INT;
            }
            if (simb->categoria != SIMB_FUNCAO)
            {
                registrarErro(no->nome, "identificador nao e uma funcao", no->numLinha);
                return TIPO_INT;
            }

            adicionarLinha(simb, no->numLinha);
            arg = no->filhos[0];
            i = 0;
            while (arg != NULL)
            {
                if (i < simb->numParams && simb->paramEhVetor[i] == 1)
                {
                    if (arg->categoria == NO_EXPRESSAO &&
                        arg->subtipo.exp == EXP_VAR)
                    {
                        Simbolo *argSimb = buscarSimbolo(arg->nome, escopoAtual);
                        if (argSimb == NULL)
                            registrarErro(arg->nome,
                                          "vetor nao declarado na chamada",
                                          arg->numLinha);
                        else if (argSimb->categoria != SIMB_VETOR)
                            registrarErro(arg->nome,
                                          "parametro espera um vetor",
                                          arg->numLinha);
                        else
                            adicionarLinha(argSimb, arg->numLinha);
                    }
                    else
                        registrarErro(no->nome, "argumento deve ser um vetor",
                                      arg->numLinha);
                }
                else
                {
                    TipoDado tipoArg = analisarExpressao(arg);
                    if (tipoArg != TIPO_INT)
                        registrarErro(no->nome,
                                      "argumento com tipo incompativel (esperado int)",
                                      arg->numLinha);
                }
                i++;
                arg = arg->irmao;
            }

            if (i != simb->numParams)
                registrarErro(no->nome,
                              "numero incorreto de argumentos na chamada",
                              no->numLinha);

            return simb->tipoDado;
    }

    return TIPO_VOID;
}

static void analisarLista(NoAST *no)
{
    while (no != NULL)
    {
        if (no->categoria == NO_DECLARACAO)
            analisarDeclaracao(no);
        else if (no->categoria == NO_COMANDO)
            analisarComando(no);
        else
            analisarExpressao(no);
        no = no->irmao;
    }
}

static void verificarMain(NoAST *raiz)
{
    NoAST *ultimo = raiz;

    if (raiz == NULL)
    {
        registrarErro("main", "programa vazio sem funcao main", 0);
        return;
    }

    while (ultimo->irmao != NULL)
        ultimo = ultimo->irmao;

    if (ultimo->categoria != NO_DECLARACAO ||
        ultimo->subtipo.decl != DECL_FUNCAO ||
        strcmp(ultimo->nome, "main") != 0 ||
        ultimo->tipoDado != TIPO_VOID ||
        ultimo->filhos[0] != NULL)
    {
        registrarErro("main",
                      "a ultima declaracao do programa deve ser 'void main(void)'",
                      ultimo->numLinha);
    }
}

int analisarSemantica(NoAST *raiz)
{
    escopoAtual = NULL;
    tipoRetornoAtual = TIPO_VOID;
    totalErros = 0;

    inicializarTabela();
    escopoAtual = obterEscopoGlobal();
    analisarLista(raiz);
    verificarMain(raiz);

    return totalErros;
}
