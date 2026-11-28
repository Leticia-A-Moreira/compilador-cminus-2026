/* ==============================================================================
 * ast.c - Implementacao das funcoes da Arvore Sintatica Abstrata (AST)
 *
 * Contem:
 *   - criacao de nos (declaracao, comando e expressao)
 *   - encadeamento de irmaos (listas)
 *   - impressao textual indentada da AST
 *   - liberacao de memoria
 * ============================================================================== */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"

/* ------------------------------------------------------------------------------
 * Funcao auxiliar (interna): aloca um no zerado e preenche os campos comuns.
 * calloc zera tudo: filhos e irmao ficam NULL, valor = 0, nome = "".
 * ------------------------------------------------------------------------------ */
static NoAST *novoNo(CategoriaNo categoria, int linha)
{
    NoAST *no = (NoAST *)calloc(1, sizeof(NoAST));
    if (no == NULL)
    {
        fprintf(stderr, "Erro interno: memoria insuficiente ao criar no da AST.\n");
        exit(1);
    }
    no->categoria = categoria;
    no->numLinha = linha;
    no->tipoDado = TIPO_VOID;
    no->operador = OP_NENHUM;
    return no;
}

/* ------------------------------------------------------------------------------
 * Criacao de nos
 * ------------------------------------------------------------------------------ */

/* 'valor' guarda o tamanho do vetor (DECL_VETOR); para os demais, passe 0. */
NoAST *criarNoDeclaracao(TipoDeclaracao subtipo, TipoDado tipoDado,
                         const char *nome, int valor, int linha)
{
    NoAST *no = novoNo(NO_DECLARACAO, linha);
    no->subtipo.decl = subtipo;
    no->tipoDado = tipoDado;
    no->valor = valor;
    if (nome != NULL)
    {
        strncpy(no->nome, nome, TAM_NOME - 1); /* -1 garante o '\0' final */
        no->nome[TAM_NOME - 1] = '\0';
    }
    return no;
}

NoAST *criarNoComando(TipoComando subtipo, int linha)
{
    NoAST *no = novoNo(NO_COMANDO, linha);
    no->subtipo.cmd = subtipo;
    return no;
}

/* O chamador (parser) preenche depois nome / valor / operador / tipoDado,
 * conforme o subtipo (ex.: EXP_NUM usa 'valor'; EXP_OP usa 'operador'). */
NoAST *criarNoExpressao(TipoExpressao subtipo, int linha)
{
    NoAST *no = novoNo(NO_EXPRESSAO, linha);
    no->subtipo.exp = subtipo;
    return no;
}

/* ------------------------------------------------------------------------------
 * adicionarIrmao: poe 'novoNo' no FIM da lista que comeca em 'lista'.
 * Retorna a cabeca da lista, entao o parser pode usar:
 *      $$ = adicionarIrmao($1, $2);
 * Tolera lista vazia (NULL) e novoNo NULL.
 * ------------------------------------------------------------------------------ */
NoAST *adicionarIrmao(NoAST *lista, NoAST *novoNo)
{
    if (lista == NULL)
        return novoNo;
    if (novoNo == NULL)
        return lista;

    NoAST *atual = lista;
    while (atual->irmao != NULL)
        atual = atual->irmao;
    atual->irmao = novoNo;
    return lista;
}

/* ------------------------------------------------------------------------------
 * Impressao textual
 * ------------------------------------------------------------------------------ */

static const char *nomeTipo(TipoDado t)
{
    return (t == TIPO_INT) ? "int" : "void";
}

static const char *nomeOperador(TipoOperador op)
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

/* Imprime so a "linha de descricao" de um no (sem filhos nem irmaos). */
static void imprimirDescricaoNo(const NoAST *no)
{
    switch (no->categoria)
    {
    case NO_DECLARACAO:
        switch (no->subtipo.decl)
        {
        case DECL_VAR:
            printf("Declaracao Var: %s %s", nomeTipo(no->tipoDado), no->nome);
            break;
        case DECL_VETOR:
            printf("Declaracao Vetor: %s %s[%d]", nomeTipo(no->tipoDado), no->nome, no->valor);
            break;
        case DECL_FUNCAO:
            printf("Declaracao Funcao: %s %s", nomeTipo(no->tipoDado), no->nome);
            break;
        case DECL_PARAM_VAR:
            printf("Parametro: %s %s", nomeTipo(no->tipoDado), no->nome);
            break;
        case DECL_PARAM_VETOR:
            printf("Parametro Vetor: %s %s[]", nomeTipo(no->tipoDado), no->nome);
            break;
        }
        break;

    case NO_COMANDO:
        switch (no->subtipo.cmd)
        {
        case CMD_BLOCO:  printf("Bloco");  break;
        case CMD_IF:     printf("If");     break;
        case CMD_WHILE:  printf("While");  break;
        case CMD_RETURN: printf("Return"); break;
        }
        break;

    case NO_EXPRESSAO:
        switch (no->subtipo.exp)
        {
        case EXP_ATRIBUICAO: printf("Atribuicao");                          break;
        case EXP_OP:         printf("Op: %s", nomeOperador(no->operador));  break;
        case EXP_NUM:        printf("Num: %d", no->valor);                  break;
        case EXP_VAR:        printf("Var: %s", no->nome);                   break;
        case EXP_VETOR:      printf("Vetor: %s[]", no->nome);               break;
        case EXP_CHAMADA:    printf("Chamada: %s", no->nome);               break;
        }
        break;
    }
    printf("  (linha %d)\n", no->numLinha);
}

/* Imprime a arvore: cada nivel de profundidade (filho) avanca 2 espacos.
 * Irmaos ficam no MESMO nivel, entao uma lista de comandos aparece alinhada. */
void imprimirAST(NoAST *raiz, int nivel)
{
    for (NoAST *no = raiz; no != NULL; no = no->irmao)
    {
        for (int i = 0; i < nivel; i++)
            printf("  ");
        imprimirDescricaoNo(no);

        for (int f = 0; f < MAX_FILHOS; f++)
            imprimirAST(no->filhos[f], nivel + 1);
    }
}

/* ------------------------------------------------------------------------------
 * liberarAST: libera filhos e irmaos. O laco sobre os irmaos evita recursao
 * muito profunda em listas longas (so os filhos usam recursao).
 * ------------------------------------------------------------------------------ */
void liberarAST(NoAST *raiz)
{
    while (raiz != NULL)
    {
        NoAST *proximo = raiz->irmao;
        for (int f = 0; f < MAX_FILHOS; f++)
            liberarAST(raiz->filhos[f]);
        free(raiz);
        raiz = proximo;
    }
}
