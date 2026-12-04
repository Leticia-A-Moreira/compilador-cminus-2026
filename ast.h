/* ==============================================================================
 * ast.h - Definicao da Arvore Sintatica Abstrata (AST) para a linguagem C-
 *
 * Este arquivo funciona como o contrato entre as fases do compilador:
 *   - O Parser (parser.y / ast.c) constroi a arvore usando estas estruturas.
 *   - O Analisador Semantico (analyze.c) percorre a arvore validando escopos e tipos.
 *   - O Gerador de Codigo Intermediario (quad.c) lineariza a arvore em 3 enderecos.
 *
 * Convencao de uso dos ponteiros filhos[0..2] (padrao Left-Child Right-Sibling):
 *   - DECL_FUNCAO   : filhos[0] = parametros  | filhos[1] = bloco (corpo)
 *   - CMD_BLOCO     : filhos[0] = decl locais | filhos[1] = lista de comandos
 *   - CMD_IF        : filhos[0] = condicao    | filhos[1] = bloco then | filhos[2] = bloco else
 *   - CMD_WHILE     : filhos[0] = condicao    | filhos[1] = corpo
 *   - CMD_RETURN    : filhos[0] = expressao de retorno (ou NULL se void)
 *   - EXP_ATRIBUICAO: filhos[0] = destino     | filhos[1] = expressao atribuida
 *   - EXP_OP        : filhos[0] = operando esq| filhos[1] = operando dir
 *   - EXP_VETOR     : filhos[0] = expressao do indice
 *   - EXP_CHAMADA   : filhos[0] = lista de argumentos (encadeados via irmao)
 *   - irmao         : encadeia listas de declaracoes, parametros, comandos e argumentos
 * ============================================================================== */

#ifndef AST_H
#define AST_H

#define MAX_FILHOS 3 // a condicao, oq fazer se for verdadeiro e oq fazer se for falso
#define TAM_NOME 64
#define TAM_ALIAS (TAM_NOME + 16)
 
// regra 5 do Apendice A do livro base
typedef enum {
    TIPO_VOID,
    TIPO_INT
} TipoDado;

typedef enum {
    NO_DECLARACAO,
    NO_COMANDO,
    NO_EXPRESSAO
} CategoriaNo;

// regras 4, 6 e 9 do Apendice A do livro base
typedef enum {
    DECL_VAR,
    DECL_VETOR,
    DECL_FUNCAO,
    DECL_PARAM_VAR,
    DECL_PARAM_VETOR
} TipoDeclaracao;

// regras 10, 15, 16 e 17 do Apendice A do livro base
typedef enum {
    CMD_BLOCO,
    CMD_IF,
    CMD_WHILE,
    CMD_RETURN
} TipoComando;

//regras 18 a 29 do Apendice A do livro base
typedef enum {
    EXP_ATRIBUICAO,
    EXP_OP,
    EXP_NUM,
    EXP_VAR,
    EXP_VETOR,
    EXP_CHAMADA
} TipoExpressao;

// regras 21, 23 e 25 do Apendice A do livro base
typedef enum {
    OP_NENHUM,
    OP_SOMA,
    OP_SUBT,
    OP_MULT,
    OP_DIV,
    OP_MENOR,
    OP_MENORIGUAL,
    OP_MAIOR,
    OP_MAIORIGUAL,
    OP_IGUAL,
    OP_DIF
} TipoOperador;

// Estrutura principal de cada no da AST
typedef struct NoAST {
    CategoriaNo categoria;

    union {
        TipoDeclaracao decl;
        TipoComando cmd;
        TipoExpressao exp;
    } subtipo;

    struct NoAST *filhos[MAX_FILHOS];
    struct NoAST *irmao; // encadeia listas (declaracoes, parametros, comandos, args) 

    int numLinha;
    TipoDado tipoDado;
    char nome[TAM_NOME];
    char alias[TAM_ALIAS];
    int valor;
    TipoOperador operador;
} NoAST;

// Funcoes de criacao, manipulacao e exibicao da AST
NoAST *criarNoDeclaracao(TipoDeclaracao subtipo, TipoDado tipoDado, const char *nome, int valor, int linha);
NoAST *criarNoComando(TipoComando subtipo, int linha);
NoAST *criarNoExpressao(TipoExpressao subtipo, int linha);
NoAST *adicionarIrmao(NoAST *lista, NoAST *novoNo);
void imprimirAST(NoAST *raiz, int nivel);
void liberarAST(NoAST *raiz);

#endif