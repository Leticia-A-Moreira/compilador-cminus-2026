#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "quad.h"

// Estado do gerador

static Instrucao3End *primeira = NULL;
static Instrucao3End *ultima = NULL;
static int contadorTemp = 0;
static int contadorRotulo = 0;

static void emitir(const char *op, const char *res, const char *a1, const char *a2)
{
    Instrucao3End *nova = (Instrucao3End *)calloc(1, sizeof(Instrucao3End));
    if (nova == NULL)
    {
        fprintf(stderr, "Erro interno: memoria insuficiente ao gerar codigo intermediario.\n");
        exit(1);
    }
    strncpy(nova->operador, op ? op : "", sizeof(nova->operador) - 1);
    strncpy(nova->resultado, res ? res : "", TAM_OPERANDO - 1);
    strncpy(nova->arg1, a1 ? a1 : "", TAM_OPERANDO - 1);
    strncpy(nova->arg2, a2 ? a2 : "", TAM_OPERANDO - 1);

    if (primeira == NULL)
        primeira = ultima = nova;
    else
    {
        ultima->proxima = nova;
        ultima = nova;
    }
}

static char *novoTemp(void)
{
    static char nome[TAM_OPERANDO];
    snprintf(nome, TAM_OPERANDO, "t%d", ++contadorTemp);
    return nome;
}

static char *novoRotulo(void)
{
    static char nome[TAM_OPERANDO];
    snprintf(nome, TAM_OPERANDO, "L%d", ++contadorRotulo);
    return nome;
}

// Traducao

static const char *textoOperador(TipoOperador op)
{
    switch (op)
    {
    case OP_SOMA:       return "+";
    case OP_SUBT:       return "-";
    case OP_MULT:       return "*";
    case OP_DIV:        return "/";
    case OP_MENOR:      return "<";
    case OP_MENORIGUAL: return "<=";
    case OP_MAIOR:      return ">";
    case OP_MAIORIGUAL: return ">=";
    case OP_IGUAL:      return "==";
    case OP_DIF:        return "!=";
    default:            return "?";
    }
}

static void gerarComando(NoAST *no);

static const char *nomeVar(const NoAST *no)
{
    return (no->alias[0] != '\0') ? no->alias : no->nome;
}
// Avalia uma expressao, emite as instrucoes necessarias e devolve o
// operando (nome de variavel, literal ou temporario) com o resultado.
static void gerarExpressao(NoAST *no, char *destino)
{
    if (no == NULL)
    {
        destino[0] = '\0';
        return;
    }

    switch (no->subtipo.exp)
    {
    case EXP_NUM:
        snprintf(destino, TAM_OPERANDO, "%d", no->valor);
        break;

    case EXP_VAR:
        snprintf(destino, TAM_OPERANDO, "%s", nomeVar(no));
        break;

    case EXP_VETOR:
    {
        char indice[TAM_OPERANDO];
        char acesso[TAM_OPERANDO * 4];
        gerarExpressao(no->filhos[0], indice);
        snprintf(acesso, sizeof(acesso), "%s[%s]", nomeVar(no), indice);
        char *t = novoTemp();
        emitir("=", t, acesso, "");
        snprintf(destino, TAM_OPERANDO, "%s", t);
        break;
    }

    case EXP_OP:
    {
        char esq[TAM_OPERANDO];
        char dir[TAM_OPERANDO];
        gerarExpressao(no->filhos[0], esq);
        gerarExpressao(no->filhos[1], dir);
        char *t = novoTemp();
        char expr[TAM_OPERANDO * 4];
        snprintf(expr, sizeof(expr), "%s %s %s", esq, textoOperador(no->operador), dir);
        emitir("=", t, expr, "");
        snprintf(destino, TAM_OPERANDO, "%s", t);
        break;
    }

    case EXP_CHAMADA:
    {
        if (strcmp(no->nome, "output") == 0)
        {
            char arg[TAM_OPERANDO];
            gerarExpressao(no->filhos[0], arg);
            emitir("output", "", arg, "");
            destino[0] = '\0';
            break;
        }
        if (strcmp(no->nome, "input") == 0)
        {
            char *t = novoTemp();
            emitir("input", t, "", "");
            snprintf(destino, TAM_OPERANDO, "%s", t);
            break;
        }

        int qtd = 0;
        for (NoAST *arg = no->filhos[0]; arg != NULL; arg = arg->irmao)
        {
            char valor[TAM_OPERANDO];
            gerarExpressao(arg, valor);
            emitir("param", "", valor, "");
            qtd++;
        }
        char *t = novoTemp();
        char contagem[TAM_OPERANDO];
        snprintf(contagem, TAM_OPERANDO, "%d", qtd);
        emitir("call", t, no->nome, contagem);
        snprintf(destino, TAM_OPERANDO, "%s", t);
        break;
    }

    case EXP_ATRIBUICAO:
    {
        char valor[TAM_OPERANDO];
        gerarExpressao(no->filhos[1], valor);
        NoAST *alvo = no->filhos[0];
        if (alvo != NULL && alvo->subtipo.exp == EXP_VETOR)
        {
            char indice[TAM_OPERANDO];
            char acesso[TAM_OPERANDO * 4];
            gerarExpressao(alvo->filhos[0], indice);
            snprintf(acesso, sizeof(acesso), "%s[%s]", nomeVar(alvo), indice);
            emitir("=", acesso, valor, "");
        }
        else if (alvo != NULL)
        {
            emitir("=", nomeVar(alvo), valor, "");
        }
        snprintf(destino, TAM_OPERANDO, "%s", valor);
        break;
    }

    default:
        destino[0] = '\0';
        break;
    }
}

static void gerarListaComandos(NoAST *lista)
{
    for (NoAST *no = lista; no != NULL; no = no->irmao)
        gerarComando(no);
}

static void gerarComando(NoAST *no)
{
    if (no == NULL)
        return;

    if (no->categoria == NO_EXPRESSAO)
    {
        char descarte[TAM_OPERANDO];
        gerarExpressao(no, descarte);
        return;
    }

    if (no->categoria != NO_COMANDO)
        return;

    switch (no->subtipo.cmd)
    {
    case CMD_BLOCO:
        gerarListaComandos(no->filhos[1]);
        break;

    case CMD_IF:
    {
        char cond[TAM_OPERANDO];
        gerarExpressao(no->filhos[0], cond);
        if (no->filhos[2] != NULL)
        {
            char rotuloSenao[TAM_OPERANDO];
            char rotuloFim[TAM_OPERANDO];
            snprintf(rotuloSenao, TAM_OPERANDO, "%s", novoRotulo());
            emitir("if_false", "", cond, rotuloSenao);
            gerarComando(no->filhos[1]);
            snprintf(rotuloFim, TAM_OPERANDO, "%s", novoRotulo());
            emitir("goto", "", rotuloFim, "");
            emitir("label", rotuloSenao, "", "");
            gerarComando(no->filhos[2]);
            emitir("label", rotuloFim, "", "");
        }
        else
        {
            char rotuloFim[TAM_OPERANDO];
            snprintf(rotuloFim, TAM_OPERANDO, "%s", novoRotulo());
            emitir("if_false", "", cond, rotuloFim);
            gerarComando(no->filhos[1]);
            emitir("label", rotuloFim, "", "");
        }
        break;
    }

    case CMD_WHILE:
    {
        char rotuloInicio[TAM_OPERANDO];
        char rotuloFim[TAM_OPERANDO];
        char cond[TAM_OPERANDO];
        snprintf(rotuloInicio, TAM_OPERANDO, "%s", novoRotulo());
        emitir("label", rotuloInicio, "", "");
        gerarExpressao(no->filhos[0], cond);
        snprintf(rotuloFim, TAM_OPERANDO, "%s", novoRotulo());
        emitir("if_false", "", cond, rotuloFim);
        gerarComando(no->filhos[1]);
        emitir("goto", "", rotuloInicio, "");
        emitir("label", rotuloFim, "", "");
        break;
    }

    case CMD_RETURN:
        if (no->filhos[0] != NULL)
        {
            char valor[TAM_OPERANDO];
            gerarExpressao(no->filhos[0], valor);
            emitir("return", "", valor, "");
        }
        else
        {
            emitir("return", "", "", "");
        }
        break;
    }
}

static void gerarDeclaracao(NoAST *no)
{
    if (no == NULL || no->categoria != NO_DECLARACAO)
        return;

    if (no->subtipo.decl == DECL_FUNCAO)
    {
        char nomeFuncao[TAM_OPERANDO];
        snprintf(nomeFuncao, TAM_OPERANDO, "%s", no->nome);
        emitir("func", nomeFuncao, "", "");
        for (NoAST *param = no->filhos[0]; param != NULL; param = param->irmao)
            emitir("param_decl", param->nome, "", "");
        gerarComando(no->filhos[1]);
        emitir("end_func", nomeFuncao, "", "");
    }
}

// Interface

void gerarCodigoIntermediario(NoAST *raiz)
{
    liberarCodigoIntermediario();
    contadorTemp = 0;
    contadorRotulo = 0;

    for (NoAST *no = raiz; no != NULL; no = no->irmao)
    {
        if (no->categoria == NO_DECLARACAO && no->subtipo.decl == DECL_FUNCAO)
            gerarDeclaracao(no);
    }
}

void imprimirCodigoIntermediario(void)
{
    printf("Codigo Intermediario (tres enderecos):\n\n");
    int linha = 0;
    for (Instrucao3End *i = primeira; i != NULL; i = i->proxima)
    {
        printf("%3d  ", linha++);
        if (strcmp(i->operador, "=") == 0)
            printf("%s = %s\n", i->resultado, i->arg1);
        else if (strcmp(i->operador, "if_false") == 0)
            printf("if_false %s goto %s\n", i->arg1, i->arg2);
        else if (strcmp(i->operador, "goto") == 0)
            printf("goto %s\n", i->arg1);
        else if (strcmp(i->operador, "label") == 0)
            printf("%s:\n", i->resultado);
        else if (strcmp(i->operador, "param") == 0)
            printf("param %s\n", i->arg1);
        else if (strcmp(i->operador, "call") == 0)
            printf("%s = call %s, %s\n", i->resultado, i->arg1, i->arg2);
        else if (strcmp(i->operador, "return") == 0)
            printf("return %s\n", i->arg1);
        else if (strcmp(i->operador, "input") == 0)
            printf("%s = input\n", i->resultado);
        else if (strcmp(i->operador, "output") == 0)
            printf("output %s\n", i->arg1);
        else if (strcmp(i->operador, "func") == 0)
            printf("func %s:\n", i->resultado);
        else if (strcmp(i->operador, "param_decl") == 0)
            printf("param_decl %s\n", i->resultado);
        else if (strcmp(i->operador, "end_func") == 0)
            printf("end_func %s\n", i->resultado);
        else
            printf("%s %s %s %s\n", i->operador, i->resultado, i->arg1, i->arg2);
    }
    printf("\n");
}

void liberarCodigoIntermediario(void)
{
    Instrucao3End *i = primeira;
    while (i != NULL)
    {
        Instrucao3End *proxima = i->proxima;
        free(i);
        i = proxima;
    }
    primeira = NULL;
    ultima = NULL;
}
