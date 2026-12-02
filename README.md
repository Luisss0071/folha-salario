# Gerenciador de Folha de Salarios (Projeto AV3)

Projeto final da disciplina Logica de Programacao II, curso de Engenharia de Software.

## Integrantes e contribuicao

| Integrante | Contribuicao |
|---|---|
| Andre Gomes Costa | Modelagem da estrutura de dados (`Funcionario`), regra de negocio (INSS, IRRF e salario liquido) e validacoes de entrada. |
| Andre Gustavo Santos Pinho | Gerenciamento dinamico de memoria (`calloc`, `realloc`, compactacao na remocao e liberacao total). |
| Andre Silva Carvalho | Operacoes CRUD, busca por matricula/nome com aritmetica de ponteiros e ordenacao por ponteiros para funcoes. |
| Breno Pimentel Cardoso | Persistencia em arquivo binario (`gravar_registro`, `ler_registro`, `fseek`/`ftell`) e geracao do relatorio em `.txt`. |
| Luis Eduardo dos Santos Brandao | Integracao do codigo-fonte em arquivo unico, testes automatizados com Valgrind, capturas de tela e documentacao (`README.md`). |

## Descricao

Sistema de cadastro de funcionarios com menu em texto, escrito em C em um unico arquivo (`src/main.c`).
Os registros ficam em um vetor alocado dinamicamente, sao gravados em arquivo binario e podem ser
recuperados em execucoes seguintes. O programa tambem gera um relatorio em texto com os totais da folha.

Funcionalidades:

- Cadastro com validacao (matricula unica e positiva, textos obrigatorios, valores nao negativos).
- Listagem em tabela.
- Busca por matricula e por trecho do nome (sem diferenciar maiusculas de minusculas).
- Edicao e remocao de registros.
- Ordenacao por nome ou por maior salario liquido.
- Consulta de um registro direto no arquivo binario, sem carregar todos os dados em memoria.
- Relatorio em `.txt` com listagem e totais.

## Como compilar

Entre na pasta `src` e compile com o comando abaixo (sem warnings):

```bash
cd src
gcc -Wall -Wextra -o programa main.c
```

## Como executar

```bash
./programa
```

Menu:

| Opcao | Acao |
|---|---|
| 1 | Cadastrar funcionario |
| 2 | Listar funcionarios |
| 3 | Buscar funcionario (matricula ou trecho do nome) |
| 4 | Editar funcionario |
| 5 | Remover funcionario |
| 6 | Ordenar registros (nome ou maior salario liquido) |
| 7 | Consultar registro no arquivo binario (por matricula) |
| 8 | Gerar relatorio em `.txt` |
| 9 | Salvar dados agora |
| 0 | Salvar e sair |

Valores em reais devem ser digitados com ponto decimal (exemplo: `2500.50`).

## Regra de negocio: calculo do salario liquido

Os parametros abaixo sao simplificados, adotados para fins academicos, e estao definidos como
constantes no inicio do `main.c`.

| Parametro | Valor |
|---|---|
| Vale-alimentacao (para todos os funcionarios) | R$ 450,00 |
| INSS | 8% sobre o salario-base |
| IRRF | 15% sobre a parte do salario-base que ultrapassa R$ 3.000,00 |
| Salario liquido minimo | R$ 0,00 |

```text
liquido = salario_base + (beneficios + vale) - (descontos + INSS + IRRF)
```

Os campos "beneficios" e "descontos" informados no cadastro sao valores adicionais, somados ao vale,
ao INSS e ao IRRF.

Limites de entrada: matricula de 1 a 99999999; valores financeiros ate R$ 10.000.000,00
(`MAX_VALOR_FINANCEIRO` no codigo).

## Estrutura de dados

A entidade principal e `Funcionario`, com matricula, nome, cargo, departamento, salario-base,
beneficios, descontos, salario liquido e `char *observacoes`. As observacoes sao alocadas
dinamicamente e podem ter qualquer tamanho.

O vetor de funcionarios comeca com capacidade 2 e dobra de tamanho com `realloc` quando enche. A
quantidade de registros e a capacidade sao controladas separadamente. Na remocao, os registros
seguintes sao deslocados para manter o vetor compacto.

## Formato do arquivo binario (`folha_salarios.dat`)

```text
[quantidade de registros: size_t]
Para cada registro:
  matricula (int)
  nome (100 bytes) | cargo (60 bytes) | departamento (60 bytes)
  salario_base | beneficios | descontos | salario_liquido (4 floats)
  tamanho das observacoes (size_t)
  texto das observacoes (sem o '\0')
```

O endereco do ponteiro `observacoes` nunca e gravado. Na leitura, o programa reserva memoria,
le os caracteres e acrescenta o `'\0'`. Como o texto tem tamanho variavel, a consulta direta (opcao 7)
le a matricula de cada registro e pula o restante com `fseek`, usando `ftell` para informar o offset.

A gravacao e feita em `folha_salarios.tmp` e renomeada ao final, para nao perder o arquivo anterior
se algo falhar. O arquivo de exemplo foi gerado no Codespaces (Linux, 64 bits); o formato depende
do tamanho de `size_t` da plataforma.

## Analise de memoria

Executado com Valgrind por meio do script `src/executar_testes.sh`:

```bash
valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes ./programa < entrada_teste.txt
```

Cenarios testados: cadastro com expansao do vetor, duplicidade, entradas invalidas, busca, edicao,
ordenacao, salvamento, consulta direta, relatorio, remocao, segunda execucao carregando o `.dat` e
fim da entrada no meio de um cadastro.

Resultado obtido nos tres cenarios:

```text
=== RESUMO DO VALGRIND ===
--- Execucao 1 ---
==5762== All heap blocks were freed -- no leaks are possible
==5762== ERROR SUMMARY: 0 errors from 0 contexts (suppressed: 0 from 0)
--- Execucao 2 ---
==5765== All heap blocks were freed -- no leaks are possible
==5765== ERROR SUMMARY: 0 errors from 0 contexts (suppressed: 0 from 0)
--- Execucao 3 ---
==5769== All heap blocks were freed -- no leaks are possible
==5769== ERROR SUMMARY: 0 errors from 0 contexts (suppressed: 0 from 0)
```

![Valgrind](prints/valgrind.png)

## Capturas de tela

Compilacao sem avisos:

![Compilacao](prints/compilacao.png)

Funcionamento:

![Menu](prints/menu.png)
![Cadastro](prints/cadastro.png)
![Listagem](prints/listagem.png)
![Busca](prints/busca.png)
![Persistencia](prints/persistencia.png)
![Consulta direta](prints/consulta_arquivo.png)
![Relatorio](prints/relatorio.png)

## Estrutura do repositorio

- `src/main.c`: codigo-fonte completo em arquivo unico.
- `src/entrada_teste.txt`: sequencia de entradas usada nos testes automatizados.
- `src/executar_testes.sh`: script que compila e executa os testes com Valgrind.
- `src/log_valgrind_execucao*.txt`: logs completos gerados pelo Valgrind.
- `exemplos/folha_salarios.dat`: arquivo binario de exemplo gerado pelo programa.
- `exemplos/relatorio_folha.txt`: relatorio em texto gerado pela opcao 8.
- `prints/`: capturas de tela da compilacao, execucao e analise de memoria.

## Limitacoes conhecidas

- Nomes com acento podem desalinhar a tabela e a ordenacao, que trabalham por byte.
- O calculo de INSS e IRRF e simplificado e nao segue as faixas reais.
- Os valores financeiros usam `float`; perto do limite maximo, os centavos perdem precisao.
- Se o arquivo `.dat` estiver corrompido, a gravacao automatica ao sair e ignorada para preservar o
  arquivo original; a opcao 9 grava mesmo assim os dados que estiverem em memoria.