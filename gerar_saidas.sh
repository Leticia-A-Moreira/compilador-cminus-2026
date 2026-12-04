#!/bin/bash
# Gera as saidas do compilador (tabela de simbolos, AST e codigo de tres
# enderecos) para cada programa de tests/ e salva em saidas/.
# Uso (na raiz do projeto, depois de rodar "make"):  bash gerar_saidas.sh
cd "$(dirname "$0")" || exit 1

if [ ! -f ./compilador ] && [ ! -f ./compilador.exe ]; then
    echo "Executavel 'compilador' nao encontrado. Rode 'make' primeiro."
    exit 1
fi

mkdir -p saidas
for f in tests/*.cm; do
    nome=$(basename "$f" .cm)
    ./compilador "$f" > "saidas/$nome.txt" 2>&1
    codigo=$?
    echo "saidas/$nome.txt  (codigo de saida: $codigo)"
done
