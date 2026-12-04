# Gramática, tokens e AST do compilador C−

Este documento descreve como a linguagem C− foi implementada neste projeto.
Ele foi escrito a partir do `lexer.l`, do `parser.y` e do `ast.h`, e serve de
apoio ao relatório e à apresentação.

A gramática segue o Apêndice A de LOUDEN, *Compiler Construction: Principles
and Practice* (1997). A numeração das regras (1 a 29) é a do livro; os nomes
dos não-terminais são os usados no `parser.y`.

## 1. Tokens (scanner)

| Grupo | Token | Lexema | Observação |
|---|---|---|---|
| Palavras reservadas | `IF` `ELSE` `INT` `RETURN` `VOID` `WHILE` | `if` `else` `int` `return` `void` `while` | minúsculas; `iff` é um identificador, não `if` |
| Valores | `NUM` | `[0-9]+` | guarda o valor inteiro |
| | `ID` | `[a-zA-Z]+` | só letras, como no livro; guarda o texto |
| Aritméticos | `SOMA` `SUBT` `MULT` `DIV` | `+` `-` `*` `/` | |
| Relacionais | `MENOR` `MENORIGUAL` `MAIOR` `MAIORIGUAL` `IGUAL` `DIF` | `<` `<=` `>` `>=` `==` `!=` | `<=` é um token só (maior casamento) |
| Atribuição | `ATRIB` | `=` | |
| Delimitadores | `PONTOVIRG` `VIRGULA` | `;` `,` | |
| | `APAR` `FPAR` | `(` `)` | |
| | `ACOL` `FCOL` | `[` `]` | |
| | `ACHAVE` `FCHAVE` | `{` `}` | |

Ignorados: espaços, tabs, `\r`, quebras de linha e comentários `/* ... */`
(podem ocupar várias linhas e não se aninham). A linha de cada token é
guardada para as mensagens de erro e para os nós da AST.

Erros léxicos (interrompem a compilação): caractere que não pertence à
linguagem, e comentário aberto sem fechamento (reportado na linha do `/*`).

## 2. Gramática

```
 1  programa            → declaracao_lista
 2  declaracao_lista    → declaracao_lista declaracao | declaracao
 3  declaracao          → var_declaracao | fun_declaracao
 4  var_declaracao      → tipo_especificador ID ;
                        | tipo_especificador ID [ NUM ] ;
 5  tipo_especificador  → int | void
 6  fun_declaracao      → tipo_especificador ID ( params ) composto_decl
 7  params              → param_lista | void
 8  param_lista         → param_lista , param | param
 9  param               → tipo_especificador ID
                        | tipo_especificador ID [ ]
10  composto_decl       → { local_declaracoes statement_lista }
11  local_declaracoes   → local_declaracoes var_declaracao | ε
12  statement_lista     → statement_lista statement | ε
13  statement           → expressao_decl | composto_decl | selecao_decl
                        | iteracao_decl | retorno_decl
14  expressao_decl      → expressao ; | ;
15  selecao_decl        → if ( expressao ) statement
                        | if ( expressao ) statement else statement
16  iteracao_decl       → while ( expressao ) statement
17  retorno_decl        → return ; | return expressao ;
18  expressao           → var = expressao | simples_expressao
19  var                 → ID | ID [ expressao ]
20  simples_expressao   → soma_expressao relacional soma_expressao
                        | soma_expressao
21  relacional          → <= | < | > | >= | == | !=
22  soma_expressao      → soma_expressao soma termo | termo
23  soma                → + | -
24  termo               → termo mult fator | fator
25  mult                → * | /
26  fator               → ( expressao ) | var | ativacao | NUM
27  ativacao            → ID ( args )
28  args                → arg_lista | ε
29  arg_lista           → arg_lista , expressao | expressao
```

Além das regras acima, o `parser.y` tem duas regras de recuperação de erro
(seção 6): `declaracao → error ;` e `statement → error ;`.

## 3. Da gramática para a AST

Cada regra devolve um nó (ou uma lista de nós) da árvore definida em `ast.h`.
Listas (declarações, parâmetros, comandos, argumentos) são encadeadas pelo
campo `irmao`; a estrutura de cada nó usa os campos `filhos[0..2]`.

| Regra | Nó criado | Filhos |
|---|---|---|
| 4 `int x;` | `DECL_VAR` | nenhum |
| 4 `int v[10];` | `DECL_VETOR` | nenhum (o tamanho fica em `valor`) |
| 6 função | `DECL_FUNCAO` | `[0]` parâmetros, `[1]` bloco |
| 7 `void` como lista de parâmetros | nenhum | `[0]` da função fica vazio |
| 9 parâmetro | `DECL_PARAM_VAR` ou `DECL_PARAM_VETOR` | nenhum |
| 10 bloco | `CMD_BLOCO` | `[0]` declarações locais, `[1]` comandos |
| 14 `;` sozinho | nenhum | — |
| 15 if | `CMD_IF` | `[0]` condição, `[1]` then, `[2]` else (opcional) |
| 16 while | `CMD_WHILE` | `[0]` condição, `[1]` corpo |
| 17 return | `CMD_RETURN` | `[0]` valor (opcional) |
| 18 atribuição | `EXP_ATRIBUICAO` | `[0]` destino, `[1]` valor |
| 19 variável | `EXP_VAR` | nenhum |
| 19 posição de vetor | `EXP_VETOR` | `[0]` índice |
| 20, 22, 24 operação | `EXP_OP` | `[0]` esquerda, `[1]` direita (operador em `operador`) |
| 26 `( expressao )` | nenhum | o nó interno é reaproveitado |
| 26 número | `EXP_NUM` | nenhum (valor em `valor`) |
| 27 chamada | `EXP_CHAMADA` | `[0]` lista de argumentos |

`input` e `output` não são palavras reservadas: chegam ao parser como `ID`
comum e viram `EXP_CHAMADA`. É a análise semântica que os conhece.

A linha de cada nó é a do token que o identifica: o `ID` em declarações,
variáveis e chamadas; o operador em `EXP_OP` e `EXP_ATRIBUICAO`; a palavra
reservada em `if`, `while` e `return`; e o `{` em blocos.

## 4. Precedência e associatividade

Da mais alta para a mais baixa:

| Nível | Operadores | Associatividade | Como a gramática garante |
|---|---|---|---|
| 1 | `*` `/` | esquerda | regra 24 (`termo`) |
| 2 | `+` `-` | esquerda | regra 22 (`soma_expressao`) |
| 3 | `<` `<=` `>` `>=` `==` `!=` | não associativos | regra 20 aceita **um** relacional; `a < b < c` é erro sintático |
| 4 | `=` | direita | regra 18; `a = b = c` vira `a = (b = c)` |

A precedência vem da própria estrutura da gramática (um não-terminal por
nível), e não de declarações `%left` no Bison.

## 5. O "else pendente"

A regra 15 é ambígua em `if (a) if (b) x; else y;`. A convenção adotada é a
de sempre: o `else` pertence ao `if` mais próximo. No `parser.y` isso é feito
com `%nonassoc LOWER_THAN_ELSE` e `%nonassoc ELSE`, e a regra do `if` sem
`else` recebe `%prec LOWER_THAN_ELSE`, o que faz o parser preferir deslocar o
`else`. Na AST, o `If` interno tem 3 filhos e o externo, 2.

## 6. Erros sintáticos e recuperação

Formato da mensagem:

```
ERRO SINTATICO: token inesperado "x", esperado ";" - LINHA: 5
```

- O token inesperado é o texto real lido (ou `fim do arquivo`).
- Os tokens esperados são os que o parser aceitaria naquele estado; quando são
  vários, aparecem separados por `ou`.
- A linha é a do token que provocou o erro. Por isso um `;` esquecido no fim
  da linha 4 é apontado na linha 5: o parser só percebe a falta ao ler o
  próximo token.

Recuperação: nos pontos `declaracao → error ;` e `statement → error ;`, o
parser descarta tokens até o próximo `;` e continua, para achar outros erros.
Depois do primeiro erro a compilação não segue para a análise semântica.

Limitação conhecida: um erro dentro do cabeçalho de uma função faz o parser
descartar tokens até o próximo `;`, que está dentro do corpo; o `}` que fecha a
função pode então gerar um segundo erro em cascata. Há um caso assim na
bateria de testes (`e02_parametro_incompleto.cm`).
