# testes-apoio

Ferramentas de apoio usadas durante o desenvolvimento. **Nao fazem parte do
compilador final nem da entrega**: servem para testar cada modulo isoladamente,
antes de a integracao estar pronta.

| Arquivo | O que faz |
|---|---|
| `teste_ast.c` | Monta uma AST a mao e imprime. Testa `ast.c` sem precisar do parser. |
| `teste_lexer.c` | Roda so o scanner e lista os tokens (linha, token, valor). |
| `exemplo_ok.cm` | Programa C- valido, usado no teste do scanner. |
| `exemplo_erro.cm` | Programa com um caractere invalido (`@`), para testar o erro lexico. |

## Como rodar

Execute os comandos **na raiz do projeto**, no terminal MSYS2 UCRT64
(precisa de GCC, Flex e Bison). A opcao `-I.` faz o compilador achar o
`ast.h` e o `parser.tab.h` da raiz.

### Teste da AST
```
gcc -Wall -Wextra -I. ast.c testes-apoio/teste_ast.c -o testes-apoio/teste_ast
./testes-apoio/teste_ast
```

### Teste do scanner
```
bison -d parser.y
flex lexer.l
gcc -Wall -Wextra -I. lex.yy.c parser.tab.c ast.c testes-apoio/teste_lexer.c -o testes-apoio/teste_lexer
./testes-apoio/teste_lexer testes-apoio/exemplo_ok.cm
./testes-apoio/teste_lexer testes-apoio/exemplo_erro.cm
```

Saida esperada do `exemplo_erro.cm`: os tokens ate a linha 4 e, em seguida,
`ERRO LEXICO: "@" - LINHA: 4`.

Os programas de exemplo da entrega (MDC, ordenacao, if/else, while e casos de
erro) ficam na pasta de exemplos, nao aqui.
