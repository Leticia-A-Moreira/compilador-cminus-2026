/* ==============================================================================
 * lexer.l - Analisador lexico (scanner) da linguagem C-
 *
 * Le o codigo-fonte e devolve ao parser um token por vez (via yylex).
 * Tambem:
 *   - conta as linhas (yylineno, mantido automaticamente pelo Flex);
 *   - ignora espacos, tabs, quebras de linha e comentarios;
 *   - em caso de erro lexico, imprime a mensagem no formato do enunciado e
 *     INTERROMPE a compilacao:
 *         ERRO LEXICO: "lexema" - LINHA: X
 *
 * Os nomes dos tokens (IF, NUM, SOMA, ...) sao declarados no parser.y; o Bison
 * gera o parser.tab.h com eles, e este arquivo o inclui.
 * ============================================================================== */

%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "parser.tab.h"

/* A cada token reconhecido, informa ao parser em que linha ele esta (o parser
 * usa isso, via @1, @2..., para preencher a linha dos nos da AST e dos erros).
 * Os tokens nunca contem '\n', entao primeira e ultima linha coincidem. */
#define YY_USER_ACTION  yylloc.first_line = yylloc.last_line = yylineno;

/* Linha em que o comentario atual foi aberto (para reportar comentario sem fim) */
static int linhaInicioComentario = 0;

/* Imprime o erro lexico no formato do enunciado e encerra a compilacao. */
static void erroLexico(const char *lexema, int linha)
{
    printf("ERRO LEXICO: \"%s\" - LINHA: %d\n", lexema, linha);
    exit(1);
}
%}

/* noyywrap : nao precisamos de varios arquivos de entrada
 * nounput/noinput : evitam avisos de funcoes nao usadas com -Wall
 * yylineno : o Flex conta as linhas sozinho (cada '\n' lido soma 1) */
%option noyywrap nounput noinput yylineno

/* Estado exclusivo: enquanto estiver dentro de um comentario, so as regras
 * marcadas com <COMENTARIO> valem. */
%x COMENTARIO

/* Identificador: letra ou '_' no inicio, seguido de letras, digitos ou '_'.
 * A regra ampliada e necessaria para nomes como if1 e my_if_var. */
ID      [a-zA-Z_][a-zA-Z_0-9]*
DIGITO  [0-9]

%%

 /* ---- Palavras reservadas ----
  * Ficam ANTES da regra de identificador. Quando duas regras casam com o mesmo
  * tamanho (ex.: "if"), o Flex escolhe a que aparece primeiro. Ja "iff" casa
  * mais longo na regra de ID, entao vira identificador (correto). */
"else"      { return ELSE; }
"if"        { return IF; }
"int"       { return INT; }
"return"    { return RETURN; }
"void"      { return VOID; }
"while"     { return WHILE; }

 /* ---- Operadores (os de dois caracteres vencem pela regra do "casamento mais
  * longo": "<=" e preferido a "<" seguido de "=") ---- */
"<="        { return MENORIGUAL; }
">="        { return MAIORIGUAL; }
"=="        { return IGUAL; }
"!="        { return DIF; }
"+"         { return SOMA; }
"-"         { return SUBT; }
"*"         { return MULT; }
"//"[^\r\n]* { /* comentario de linha: ignora ate a quebra */ }
"/"         { return DIV; }
"<"         { return MENOR; }
">"         { return MAIOR; }
"="         { return ATRIB; }

 /* ---- Delimitadores ---- */
";"         { return PONTOVIRG; }
","         { return VIRGULA; }
"("         { return APAR; }
")"         { return FPAR; }
"["         { return ACOL; }
"]"         { return FCOL; }
"{"         { return ACHAVE; }
"}"         { return FCHAVE; }

 /* ---- Numeros e identificadores ----
  * Um numero seguido de letras/_ e um lexema malformado, nao dois tokens. */
{DIGITO}+[a-zA-Z_][a-zA-Z_0-9]* { erroLexico(yytext, yylineno); }
{DIGITO}+   { yylval.num = atoi(yytext); return NUM; }
{ID}        { yylval.id = strdup(yytext);  return ID; }

 /* ---- Comentarios: abre com barra-asterisco e fecha com asterisco-barra.
  * Podem ocupar varias linhas; o yylineno continua contando dentro deles. ---- */
"/*"                { linhaInicioComentario = yylineno; BEGIN(COMENTARIO); }
<COMENTARIO>"*/"    { BEGIN(INITIAL); }
<COMENTARIO>.|\n    { /* ignora o conteudo do comentario */ }
<COMENTARIO><<EOF>> { erroLexico("/*", linhaInicioComentario); }

 /* ---- Espacos em branco ('\r' incluido: arquivos do Windows terminam
  * linhas com \r\n) ---- */
[ \t\r\n]+  { /* ignora */ }

 /* ---- Qualquer outro caractere nao pertence a linguagem: erro lexico ---- */
 /* Agrupa bytes UTF-8 para que o lexema invalido seja impresso completo. */
[\x80-\xFF]+ { erroLexico(yytext, yylineno); }
.           { erroLexico(yytext, yylineno); }

%%
