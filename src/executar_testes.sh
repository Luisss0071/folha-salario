#!/bin/bash
# Compila o main.c, roda tres cenarios com o Valgrind e mostra o resumo.
# Uso: bash executar_testes.sh   (na pasta onde estao main.c e entrada_teste.txt)

if [ ! -f main.c ] || [ ! -f entrada_teste.txt ]; then
    echo "Coloque main.c e entrada_teste.txt na mesma pasta deste script."
    exit 1
fi

if ! command -v valgrind > /dev/null 2>&1; then
    echo "Valgrind nao encontrado. Instale com:"
    echo "  sudo apt-get update && sudo apt-get install -y valgrind"
    exit 1
fi

rm -f folha_salarios.dat folha_salarios.tmp relatorio_folha.txt

echo "=== 1) Compilacao do edital (nao pode aparecer nenhum warning) ==="
gcc -Wall -Wextra -o programa main.c || exit 1
echo "(fim da compilacao)"
echo

echo "=== 2) Compilacao com -g para o Valgrind mostrar as linhas ==="
gcc -Wall -Wextra -g -o programa main.c || exit 1
echo

OPCOES="--leak-check=full --show-leak-kinds=all --track-origins=yes"

echo "=== 3) Execucao 1: cenario completo (arquivo .dat ainda nao existe) ==="
valgrind $OPCOES ./programa < entrada_teste.txt > saida_execucao1.txt 2> log_valgrind_execucao1.txt

echo "=== 4) Execucao 2: carrega o .dat e consulta direto no arquivo ==="
printf '2\n7\n1002\n0\n' | valgrind $OPCOES ./programa > saida_execucao2.txt 2> log_valgrind_execucao2.txt

echo "=== 5) Execucao 3: fim da entrada no meio de um cadastro ==="
printf '1\n2001\n' | valgrind $OPCOES ./programa > saida_execucao3.txt 2> log_valgrind_execucao3.txt

echo
echo "=== RESUMO DO VALGRIND ==="
for n in 1 2 3; do
    echo "--- Execucao $n ---"
    grep -E "All heap blocks were freed|ERROR SUMMARY|definitely lost|indirectly lost" log_valgrind_execucao$n.txt
done

echo
echo "Arquivos gerados: folha_salarios.dat, relatorio_folha.txt, saida_execucao*.txt, log_valgrind_execucao*.txt"
echo "Esperado em cada execucao: 'All heap blocks were freed' e 'ERROR SUMMARY: 0 errors'."