# Bateria de testes do compilador C-

Programas em `testes-apoio/bateria/`. O prefixo do nome indica o tipo:

| Prefixo | Tipo | Esperado |
|---|---|---|
| `v` | validos | compila; imprime tabela de simbolos e AST |
| `l` | erro lexico | para no scanner |
| `e` | erro sintatico | mensagens de erro sintatico; nao chega ao semantico |
| `s` | erro semantico | mensagens de erro semantico; nao imprime tabela/AST |

## Como rodar

Na raiz do projeto, no MSYS2 UCRT64 (enquanto o quad.c nao existe, use `-DSEM_QUAD`):

```
bison -d parser.y
flex lexer.l
gcc -std=gnu99 -Wall -Wextra -DSEM_QUAD -I. main.c parser.tab.c lex.yy.c ast.c symtab.c analyze.c -o compilador
bash testes-apoio/rodar_bateria.sh v     # so os validos
bash testes-apoio/rodar_bateria.sh l     # so os lexicos
bash testes-apoio/rodar_bateria.sh e     # so os sintaticos
bash testes-apoio/rodar_bateria.sh s     # so os semanticos
bash testes-apoio/rodar_bateria.sh       # todos (saida longa)
```

## Gabarito

ATENCAO: o gabarito foi calculado a mao, nao com o compilador. Se algo divergir,
pode ser erro do compilador OU do gabarito: confira com calma antes de mudar.

### Validos (sem mensagem de erro)

| Arquivo | O que conferir na AST |
|---|---|
| `v01_else_pendente` | o `else` pertence ao `if` de DENTRO: o `If` externo tem 2 filhos (condicao e o `If` interno); o `If` interno tem 3 (condicao, then, else) |
| `v02_mdc` | `gcd` chamando a si mesma; no argumento, `Op: -` com `Op: *` dentro, e `Op: /` dentro do `*` (`u - ((u / v) * v)`) |
| `v03_vetor_parametro` | `Parametro Vetor: int v[]`; chamada `soma(dados, 5)` com `Var: dados`; `Vetor: v[]` dentro do while |
| `v04_precedencia` | 1o output: `Op: -` na raiz, com `Op: +` (a, `Op: *`(b,c)) a esquerda e `Op: /` a direita; `a = b = c` vira atribuicao dentro de atribuicao |
| `v05_vazios_e_blocos` | `;` sozinho nao gera no; bloco aninhado dentro do `main`; `Return` sem filho em `nada`; `Chamada: nada` sem filhos |

### Lexicos

| Arquivo | Mensagem esperada |
|---|---|
| `l01_comentario_aberto` | `ERRO LEXICO: "/*" - LINHA: 2` |
| `l02_exclamacao_sozinha` | `ERRO LEXICO: "!" - LINHA: 4` |
| `l03_identificador_com_digito` | NAO e erro lexico (identificador so tem letras): vira erro SINTATICO na linha 1, `token inesperado "1"` |

### Sintaticos

| Arquivo | Esperado |
|---|---|
| `e01_falta_chave` | `token inesperado "fim do arquivo"`, esperado inclui `}`; LINHA 4 ou 5 (depende do Enter final) |
| `e02_parametro_incompleto` | `token inesperado ")", esperado "int" ou "void" - LINHA: 1`; provavel 2o erro em cascata no `}` (mostra o limite da recuperacao) |
| `e03_else_sem_if` | 1 erro: `token inesperado "else" ... LINHA: 4` (lista longa de esperados) |
| `e04_dois_erros` | 2 erros: LINHA 4 e LINHA 5, token inesperado `;` nos dois (prova que a recuperacao continua) |
| `e05_vetor_sem_tamanho` | `token inesperado "]", esperado "numero" - LINHA: 1` |

### Semanticos

| Arquivo | Esperado |
|---|---|
| `s01_chamada_nao_declarada` | `identificador "foo" - LINHA: 3` |
| `s02_variavel_void` | `identificador "v" - LINHA: 1` |
| `s03_sem_main` | `identificador "main" - LINHA: 1` |
| `s04_void_em_expressao` | `identificador "=" - LINHA: 8` |
| `s05_return_errado` | 2 erros: `identificador "return" - LINHA: 3` e `identificador "return" - LINHA: 7` |
| `s06_vetor_sem_indice` | `identificador "v" - LINHA: 6` |
