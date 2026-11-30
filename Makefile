# ==============================================================================
# Makefile - Compilador para a linguagem C-
# Automatiza a geracao do parser (Bison), do scanner (Flex) e a compilacao (GCC)
# ==============================================================================

# Compilador C utilizado e flags de compilacao:
# -Wall -Wextra : ativa avisos extras para ajudar a detectar bugs cedo
# -g : inclui informacoes de depuracao no executavel
CC = gcc
CFLAGS = -std=gnu99 -Wall -Wextra -g
TARGET = compilador

# Lista de todos os arquivos-fonte .c que compoem o compilador
# (parser.tab.c e lex.yy.c sao gerados automaticamente pelo Bison e Flex)
SRCS = main.c \
       parser.tab.c \
       lex.yy.c \
       ast.c \
       symtab.c \
       analyze.c \
       quad.c

# Regra padrao: executada quando digitamos apenas "make" no terminal
all: $(TARGET)

# Regra de compilacao final, depende dos arquivos .c e .h
$(TARGET): $(SRCS) ast.h symtab.h analyze.h quad.h parser.tab.h
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET)

# Regra do Bison (Analisador Sintatico):
#     A flag -d gera o parser.tab.h com as definicoes de tokens usadas pelo Flex
parser.tab.c parser.tab.h: parser.y ast.h
	bison -d parser.y

# Regra do Flex (Analisador Lexico):
#     Depende de parser.tab.h para garantir que o Bison rode antes do Flex
lex.yy.c: lexer.l parser.tab.h
	flex lexer.l

# Uso no terminal: "make clean"
clean:
	rm -f $(TARGET) $(TARGET).exe lex.yy.c parser.tab.c parser.tab.h *.o

# Indica ao make que "all" e "clean" sao nomes de comandos, nao arquivos reais
.PHONY: all clean
