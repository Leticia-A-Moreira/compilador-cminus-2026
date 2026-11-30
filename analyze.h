/* ==============================================================================
 * analyze.h - Analisador Semantico da linguagem C-
 *
 * Percorre a AST construida pelo parser, popula a Tabela de Simbolos e verifica
 * todas as regras semanticas do Apendice A do Louden.
 * ============================================================================== */

#ifndef ANALYZE_H
#define ANALYZE_H

#include "ast.h"

// Executa a analise semantica a partir da raiz da AST
// Retorna o numero total de erros semanticos encontrados
int analisarSemantica(NoAST *raiz);

#endif