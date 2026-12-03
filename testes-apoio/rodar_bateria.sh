#!/bin/bash
# Roda os programas da bateria com o compilador.
# Uso (na raiz do projeto):  bash testes-apoio/rodar_bateria.sh [prefixo]
#   prefixos: v (validos)  l (lexicos)  e (sintaticos)  s (semanticos)
#   sem argumento: roda todos
cd "$(dirname "$0")/.." || exit 1
for f in testes-apoio/bateria/${1}*.cm; do
    echo
    echo "################ $f"
    ./compilador "$f"
    echo "[codigo de saida: $?]"
done
