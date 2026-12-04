/* ==============================================================================
 * parser.y - Analisador sintatico (Bison) da linguagem C-
 *
 * Reconhece a gramatica do Apendice A do livro de Louden e, ao mesmo tempo,
 * constroi a AST (usando as funcoes de ast.c). Cada regra devolve em $$ o
 * (sub)no da arvore correspondente.
 *
 * Erros sintaticos sao impressos no formato do enunciado:
 *     ERRO SINTATICO: token inesperado "token", esperado "token" - LINHA: X
 * e o parser tenta se recuperar (regras com o token especial 'error') para
 * continuar e achar outros erros.
 *
 * Saidas para o restante do compilador:
 *     arvoreRaiz          - raiz da AST (lista de declaracoes globais)
 *     numErrosSintaticos  - quantos erros sintaticos foram encontrados
 * ============================================================================== */

/* Estas duas diretivas pedem ao Bison: (1) numeros de linha para cada simbolo
 * (@1, @2, ...) e (2) mensagem de erro sintatico personalizada por nos. */
%locations
%define parse.error custom

/* Este bloco vai tambem para o parser.tab.h (que o lexer.l inclui). Precisamos
 * do ast.h aqui porque a %union abaixo usa os tipos da AST. */
%code requires {
#include "ast.h"
}

/* Codigo C auxiliar. Usamos o bloco "code" (e nao o prologo classico do
 * Bison) porque ele e colocado DEPOIS do bloco 'requires' acima, ou seja,
 * depois do ast.h. O prologo classico vai para o topo do arquivo gerado,
 * antes de o tipo NoAST existir. */
%code {
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Fornecidos pelo scanner (lexer.l / Flex) */
int   yylex(void);
extern char *yytext;     /* texto do ultimo token lido */
extern int   yylineno;   /* linha atual */

void yyerror(const char *msg);

/* Resultados do parser, usados pelo main e pelas fases seguintes */
NoAST *arvoreRaiz         = NULL;
int    numErrosSintaticos = 0;

/* Copia o texto do identificador (alocado com strdup no scanner) para o no da
 * AST e libera a copia temporaria. */
static void copiarNome(NoAST *no, char *id)
{
    strncpy(no->nome, id, TAM_NOME - 1);
    no->nome[TAM_NOME - 1] = '\0';
    free(id);
}
}

/* Tipos dos valores que acompanham tokens e regras */
%union {
    int          num;   /* valor de um NUM                         */
    char        *id;    /* texto de um ID (strdup feito no scanner) */
    TipoDado     tipo;  /* int ou void                              */
    TipoOperador op;    /* operador aritmetico ou relacional        */
    NoAST       *no;    /* no da AST                                */
}

/* Palavras reservadas */
%token IF ELSE INT RETURN VOID WHILE

/* Numero e identificador (carregam valor) */
%token <num> NUM
%token <id>  ID

/* Operadores */
%token SOMA SUBT MULT DIV
%token MENOR MENORIGUAL MAIOR MAIORIGUAL IGUAL DIF ATRIB

/* Delimitadores */
%token PONTOVIRG VIRGULA APAR FPAR ACOL FCOL ACHAVE FCHAVE

/* Identificadores descartados durante a recuperacao de erro sao liberados */
%destructor { free($$); } <id>

/* Resolve o "else pendente": um 'else' casa com o 'if' mais proximo.
 * LOWER_THAN_ELSE e so um marcador de precedencia (nao e um token real). */
%nonassoc LOWER_THAN_ELSE
%nonassoc ELSE

/* Tipo do valor de cada nao-terminal */
%type <tipo> tipo_especificador
%type <op>   relacional soma mult
%type <no>   programa declaracao_lista declaracao var_declaracao fun_declaracao
%type <no>   params param_lista param composto_decl local_declaracoes
%type <no>   statement_lista statement expressao_decl selecao_decl
%type <no>   iteracao_decl retorno_decl expressao var simples_expressao
%type <no>   soma_expressao termo fator ativacao args arg_lista

/* Conflito shift/reduce conhecido e intencional: ao ver 'error' logo apos as
 * declaracoes locais, o parser DESLOCA (recupera o erro dentro do bloco) em vez
 * de reduzir a lista de comandos vazia. O Bison ja escolhe o deslocamento. */
%expect 1
%start programa

%%

/* ---- 1. Programa: lista de declaracoes globais ---- */
programa
    : declaracao_lista          { arvoreRaiz = $1; $$ = $1; }
    ;

/* ---- 2. Lista de declaracoes: encadeadas como irmaos ---- */
declaracao_lista
    : declaracao_lista declaracao   { $$ = adicionarIrmao($1, $2); }
    | declaracao                    { $$ = $1; }
    ;

/* ---- 3. Declaracao: variavel ou funcao.
 *      Recuperacao de erro: se algo der errado no nivel global, descarta ate o
 *      proximo ';' e continua. ---- */
declaracao
    : var_declaracao            { $$ = $1; }
    | fun_declaracao            { $$ = $1; }
    | error PONTOVIRG           { yyerrok; $$ = NULL; }
    ;

/* ---- 4. Declaracao de variavel simples ou vetor ---- */
var_declaracao
    : tipo_especificador ID PONTOVIRG
        {
            $$ = criarNoDeclaracao(DECL_VAR, $1, $2, 0, @2.first_line);
            free($2);
        }
    | tipo_especificador ID ACOL NUM FCOL PONTOVIRG
        {
            /* para vetor, o campo 'valor' guarda o tamanho */
            $$ = criarNoDeclaracao(DECL_VETOR, $1, $2, $4, @2.first_line);
            free($2);
        }
    ;

/* ---- 5. Tipo ---- */
tipo_especificador
    : INT                       { $$ = TIPO_INT; }
    | VOID                      { $$ = TIPO_VOID; }
    ;

/* ---- 6. Declaracao de funcao: filhos[0] = parametros, filhos[1] = corpo ---- */
fun_declaracao
    : tipo_especificador ID APAR params FPAR composto_decl
        {
            $$ = criarNoDeclaracao(DECL_FUNCAO, $1, $2, 0, @2.first_line);
            $$->filhos[0] = $4;
            $$->filhos[1] = $6;
            free($2);
        }
    ;

/* ---- 7. Parametros: lista, ou 'void' (sem parametros = NULL) ---- */
params
    : param_lista               { $$ = $1; }
    | VOID                      { $$ = NULL; }
    ;

/* ---- 8. Lista de parametros ---- */
param_lista
    : param_lista VIRGULA param { $$ = adicionarIrmao($1, $3); }
    | param                     { $$ = $1; }
    ;

/* ---- 9. Um parametro: variavel simples ou vetor (int a[]) ---- */
param
    : tipo_especificador ID
        {
            $$ = criarNoDeclaracao(DECL_PARAM_VAR, $1, $2, 0, @2.first_line);
            free($2);
        }
    | tipo_especificador ID ACOL FCOL
        {
            $$ = criarNoDeclaracao(DECL_PARAM_VETOR, $1, $2, 0, @2.first_line);
            free($2);
        }
    ;

/* ---- 10. Bloco: filhos[0] = declaracoes locais, filhos[1] = comandos ---- */
composto_decl
    : ACHAVE local_declaracoes statement_lista FCHAVE
        {
            $$ = criarNoComando(CMD_BLOCO, @1.first_line);
            $$->filhos[0] = $2;
            $$->filhos[1] = $3;
        }
    ;

/* ---- 11. Declaracoes locais (podem ser vazias) ---- */
local_declaracoes
    : local_declaracoes var_declaracao  { $$ = adicionarIrmao($1, $2); }
    | local_declaracoes error PONTOVIRG { yyerrok; $$ = $1; }
    | /* vazio */                       { $$ = NULL; }
    ;

/* ---- 12. Lista de comandos (pode ser vazia) ---- */
statement_lista
    : statement_lista statement         { $$ = adicionarIrmao($1, $2); }
    | /* vazio */                       { $$ = NULL; }
    ;

/* ---- 13. Comando. Recuperacao de erro: descarta ate o proximo ';'. ---- */
statement
    : expressao_decl            { $$ = $1; }
    | composto_decl             { $$ = $1; }
    | selecao_decl              { $$ = $1; }
    | iteracao_decl             { $$ = $1; }
    | retorno_decl              { $$ = $1; }
    | error PONTOVIRG           { yyerrok; $$ = NULL; }
    ;

/* ---- 14. Comando de expressao (o ';' sozinho nao gera no) ---- */
expressao_decl
    : expressao PONTOVIRG       { $$ = $1; }
    | PONTOVIRG                 { $$ = NULL; }
    ;

/* ---- 15. if / if-else: filhos = {condicao, then, else} ---- */
selecao_decl
    : IF APAR expressao FPAR statement %prec LOWER_THAN_ELSE
        {
            $$ = criarNoComando(CMD_IF, @1.first_line);
            $$->filhos[0] = $3;
            $$->filhos[1] = $5;
        }
    | IF APAR expressao FPAR statement ELSE statement
        {
            $$ = criarNoComando(CMD_IF, @1.first_line);
            $$->filhos[0] = $3;
            $$->filhos[1] = $5;
            $$->filhos[2] = $7;
        }
    ;

/* ---- 16. while: filhos = {condicao, corpo} ---- */
iteracao_decl
    : WHILE APAR expressao FPAR statement
        {
            $$ = criarNoComando(CMD_WHILE, @1.first_line);
            $$->filhos[0] = $3;
            $$->filhos[1] = $5;
        }
    ;

/* ---- 17. return (com ou sem valor) ---- */
retorno_decl
    : RETURN PONTOVIRG
        { $$ = criarNoComando(CMD_RETURN, @1.first_line); }
    | RETURN expressao PONTOVIRG
        {
            $$ = criarNoComando(CMD_RETURN, @1.first_line);
            $$->filhos[0] = $2;
        }
    ;

/* ---- 18. Expressao: atribuicao ou expressao simples.
 *      Atribuicao: filhos[0] = destino (variavel), filhos[1] = valor ---- */
expressao
    : var ATRIB expressao
        {
            $$ = criarNoExpressao(EXP_ATRIBUICAO, @2.first_line);
            $$->filhos[0] = $1;
            $$->filhos[1] = $3;
        }
    | simples_expressao         { $$ = $1; }
    ;

/* ---- 19. Variavel: simples ou posicao de vetor (filhos[0] = indice) ---- */
var
    : ID
        {
            $$ = criarNoExpressao(EXP_VAR, @1.first_line);
            copiarNome($$, $1);
        }
    | ID ACOL expressao FCOL
        {
            $$ = criarNoExpressao(EXP_VETOR, @1.first_line);
            copiarNome($$, $1);
            $$->filhos[0] = $3;
        }
    ;

/* ---- 20. Expressao relacional (<, <=, ...) ---- */
simples_expressao
    : soma_expressao relacional soma_expressao
        {
            $$ = criarNoExpressao(EXP_OP, @2.first_line);
            $$->operador = $2;
            $$->filhos[0] = $1;
            $$->filhos[1] = $3;
        }
    | soma_expressao            { $$ = $1; }
    ;

/* ---- 21. Operadores relacionais ---- */
relacional
    : MENORIGUAL                { $$ = OP_MENORIGUAL; }
    | MENOR                     { $$ = OP_MENOR; }
    | MAIOR                     { $$ = OP_MAIOR; }
    | MAIORIGUAL                { $$ = OP_MAIORIGUAL; }
    | IGUAL                     { $$ = OP_IGUAL; }
    | DIF                       { $$ = OP_DIF; }
    ;

/* ---- 22. Soma e subtracao (associativas a esquerda) ---- */
soma_expressao
    : soma_expressao soma termo
        {
            $$ = criarNoExpressao(EXP_OP, @2.first_line);
            $$->operador = $2;
            $$->filhos[0] = $1;
            $$->filhos[1] = $3;
        }
    | termo                     { $$ = $1; }
    ;

/* ---- 23. ---- */
soma
    : SOMA                      { $$ = OP_SOMA; }
    | SUBT                      { $$ = OP_SUBT; }
    ;

/* ---- 24. Multiplicacao e divisao (precedencia maior que soma) ---- */
termo
    : termo mult fator
        {
            $$ = criarNoExpressao(EXP_OP, @2.first_line);
            $$->operador = $2;
            $$->filhos[0] = $1;
            $$->filhos[1] = $3;
        }
    | fator                     { $$ = $1; }
    ;

/* ---- 25. ---- */
mult
    : MULT                      { $$ = OP_MULT; }
    | DIV                       { $$ = OP_DIV; }
    ;

/* ---- 26. Fator: parenteses, variavel, chamada de funcao ou numero ---- */
fator
    : APAR expressao FPAR       { $$ = $2; }
    | var                       { $$ = $1; }
    | ativacao                  { $$ = $1; }
    | NUM
        {
            $$ = criarNoExpressao(EXP_NUM, @1.first_line);
            $$->valor = $1;
            $$->tipoDado = TIPO_INT;
        }
    ;

/* ---- 27. Chamada de funcao: filhos[0] = lista de argumentos ---- */
ativacao
    : ID APAR args FPAR
        {
            $$ = criarNoExpressao(EXP_CHAMADA, @1.first_line);
            copiarNome($$, $1);
            $$->filhos[0] = $3;
        }
    ;

/* ---- 28. Argumentos (podem ser vazios) ---- */
args
    : arg_lista                 { $$ = $1; }
    | /* vazio */               { $$ = NULL; }
    ;

/* ---- 29. Lista de argumentos ---- */
arg_lista
    : arg_lista VIRGULA expressao   { $$ = adicionarIrmao($1, $3); }
    | expressao                     { $$ = $1; }
    ;

%%

/* ==============================================================================
 * Tratamento de erros
 * ============================================================================== */

/* Texto "amigavel" de cada token, para as mensagens de "esperado". */
static const char *nomeSimbolo(yysymbol_kind_t s)
{
    switch (s)
    {
    case YYSYMBOL_YYEOF:      return "fim do arquivo";
    case YYSYMBOL_IF:         return "if";
    case YYSYMBOL_ELSE:       return "else";
    case YYSYMBOL_INT:        return "int";
    case YYSYMBOL_RETURN:     return "return";
    case YYSYMBOL_VOID:       return "void";
    case YYSYMBOL_WHILE:      return "while";
    case YYSYMBOL_NUM:        return "numero";
    case YYSYMBOL_ID:         return "identificador";
    case YYSYMBOL_SOMA:       return "+";
    case YYSYMBOL_SUBT:       return "-";
    case YYSYMBOL_MULT:       return "*";
    case YYSYMBOL_DIV:        return "/";
    case YYSYMBOL_MENOR:      return "<";
    case YYSYMBOL_MENORIGUAL: return "<=";
    case YYSYMBOL_MAIOR:      return ">";
    case YYSYMBOL_MAIORIGUAL: return ">=";
    case YYSYMBOL_IGUAL:      return "==";
    case YYSYMBOL_DIF:        return "!=";
    case YYSYMBOL_ATRIB:      return "=";
    case YYSYMBOL_PONTOVIRG:  return ";";
    case YYSYMBOL_VIRGULA:    return ",";
    case YYSYMBOL_APAR:       return "(";
    case YYSYMBOL_FPAR:       return ")";
    case YYSYMBOL_ACOL:       return "[";
    case YYSYMBOL_FCOL:       return "]";
    case YYSYMBOL_ACHAVE:     return "{";
    case YYSYMBOL_FCHAVE:     return "}";
    default:                  return "token valido";
    }
}

/* Chamada pelo Bison a cada erro sintatico. Monta a mensagem do enunciado:
 *   ERRO SINTATICO: token inesperado "X", esperado "Y" ou "Z" - LINHA: N
 *
 * - "X" e o texto real do token que causou o erro (ou "fim do arquivo");
 * - os "esperados" sao os tokens que o parser aceitaria naquele ponto;
 * - a linha e a do token que causou o erro (yylloc guarda a do ultimo lido). */
static int yyreport_syntax_error(const yypcontext_t *ctx)
{
    enum { MAX_ESPERADOS = 16 };
    yysymbol_kind_t esperados[MAX_ESPERADOS];

    int n = yypcontext_expected_tokens(ctx, esperados, MAX_ESPERADOS);
    if (n < 0)
        return n; /* erro interno: devolve ao Bison */

    yysymbol_kind_t inesperado = yypcontext_token(ctx);

    printf("ERRO SINTATICO: token inesperado \"%s\"",
           (inesperado == YYSYMBOL_YYEOF) ? "fim do arquivo" : yytext);

    if (n == 0)
    {
        /* Quando ha mais tokens possiveis que MAX_ESPERADOS, o Bison nao
         * lista nenhum; usamos um texto generico. */
        printf(", esperado \"token valido\"");
    }
    else
    {
        printf(", esperado \"");
        for (int i = 0; i < n; i++)
        {
            if (i > 0)
                printf("\" ou \"");
            printf("%s", nomeSimbolo(esperados[i]));
        }
        printf("\"");
    }

    printf(" - LINHA: %d\n", yylloc.first_line);
    numErrosSintaticos++;
    return 0;
}

/* Outros erros do Bison (ex.: falta de memoria). Os erros de sintaxe passam
 * por yyreport_syntax_error acima. */
void yyerror(const char *msg)
{
    printf("ERRO SINTATICO: %s - LINHA: %d\n", msg, yylineno);
    numErrosSintaticos++;
}
