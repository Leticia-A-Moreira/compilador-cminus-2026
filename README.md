# Compilador para a linguagem C−

Compilador da linguagem didática C− (Apêndice A de Kenneth C. Louden),
desenvolvido para a disciplina de Compiladores. O compilador recebe um
arquivo-fonte `.cm` e produz, no terminal, três saídas: a Tabela de Símbolos,
a Árvore Sintática Abstrata (AST) e o Código Intermediário de três endereços.

## Fases do compilador

1. **Scanner (léxico)** — `lexer.l`: quebra o código-fonte em tokens.
2. **Parser (sintático) e AST** — `parser.y`, `ast.c`/`ast.h`: verifica a
   gramática e constrói a árvore sintática.
3. **Tabela de Símbolos** — `symtab.c`/`symtab.h`: registra identificadores,
   tipos e escopos.
4. **Analisador semântico** — `analyze.c`/`analyze.h`: valida escopos,
   declarações e tipos.
5. **Código Intermediário** — `quad.c`/`quad.h`: lineariza a AST em instruções
   de três endereços.

A orquestração das fases fica em `main.c`.

## Pré-requisitos

- **GCC** (ou outro compilador C). No Windows, recomenda-se o MSYS2/MinGW.
- **Flex** — geração do scanner.
- **Bison** — geração do parser.
- **Make** — automação da compilação.

No MSYS2, os pacotes podem ser instalados com:

```
pacman -S gcc flex bison make
```

## Compilação

Na raiz do projeto:

```
make
```

O comando executa o Bison, o Flex e o GCC, gerando o executável `compilador`.
Para remover os artefatos gerados:

```
make clean
```

## Execução

Passe o arquivo-fonte `.cm` como argumento:

```
./compilador caminho/para/programa.cm
```

Ao final, o compilador imprime, nesta ordem:

1. a Tabela de Símbolos completa;
2. a AST em formato textual indentado;
3. o Código Intermediário de três endereços.

## Mensagens de erro

A compilação é interrompida e exibe uma mensagem no formato correspondente ao
tipo de erro encontrado:

```
ERRO LEXICO: "lexema" - LINHA: X
ERRO SINTATICO: token inesperado "token", esperado "token" - LINHA: X
ERRO SEMANTICO: identificador "id" - LINHA: X
```

## Programas de teste

A pasta `tests/` reúne exemplos usados para validar o compilador.

Casos válidos:

| Arquivo | O que exercita |
|---|---|
| `mdc.cm` | máximo divisor comum, laço `while` e chamada de função |
| `ordenacao.cm` | ordenação de vetor por seleção, laços aninhados |
| `ifelse.cm` | comando condicional com `else` encadeado |
| `while.cm` | laço `while` e acumulador |
| `precedencia.cm` | precedência de operadores e uso de parênteses |

Casos de erro proposital:

| Arquivo | Erro provocado |
|---|---|
| `erro_lexico.cm` | caractere inválido (`@`) |
| `erro_sintatico.cm` | ponto e vírgula ausente |
| `erro_semantico.cm` | uso de variável não declarada |

Exemplo de execução de um caso válido:

```
./compilador tests/mdc.cm
```

## Exemplo de código intermediário

Para a expressão `x = a + b * c`, o código de três endereços gerado tem no
máximo uma operação por linha:

```
t1 = b * c
t2 = a + t1
x = t2
```
