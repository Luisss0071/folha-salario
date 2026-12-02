# Gerenciador de Folha de Salários (Projeto AV3)

Projeto final da disciplina Lógica de Programação II, curso de Engenharia de Software.

## Integrantes e contribuição

| Integrante | Contribuição |
|---|---|
| André Gomes Costa | Modelagem da estrutura de dados (`Funcionario`), regra de negócio (INSS, IRRF e salário líquido) e validações de entrada. |
| André Gustavo Santos Pinho | Gerenciamento dinâmico de memória (`calloc`, `realloc`, compactação na remoção e liberação total). |
| André Silva Carvalho | Operações CRUD, busca por matrícula/nome com aritmética de ponteiros e ordenação por ponteiros para funções. |
| Breno Pimentel Cardoso | Persistência em arquivo binário (`gravar_registro`, `ler_registro`, `fseek`/`ftell`) e geração do relatório em `.txt`. |
| Luís Eduardo dos Santos Brandão | Integração do código-fonte em arquivo único, testes automatizados com Valgrind, capturas de tela e documentação (`README.md`). |

## Descrição

Sistema de cadastro de funcionários com menu em texto, escrito em C em um único arquivo (`src/main.c`).
Os registros ficam em um vetor alocado dinamicamente, são gravados em arquivo binário e podem ser
recuperados em execuções seguintes. O programa também gera um relatório em texto com os totais da folha.

Funcionalidades:

- Cadastro com validação (matrícula única e positiva, textos obrigatórios, valores não negativos).
- Listagem em tabela.
- Busca por matrícula e por trecho do nome (sem diferenciar maiúsculas de minúsculas).
- Edição e remoção de registros.
- Ordenação por nome ou por maior salário líquido.
- Consulta de um registro direto no arquivo binário, sem carregar todos os dados em memória.
- Relatório em `.txt` com listagem e totais.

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

| Opção | Ação |
|---|---|
| 1 | Cadastrar funcionário |
| 2 | Listar funcionários |
| 3 | Buscar funcionário (matrícula ou trecho do nome) |
| 4 | Editar funcionário |
| 5 | Remover funcionário |
| 6 | Ordenar registros (nome ou maior salário líquido) |
| 7 | Consultar registro no arquivo binário (por matrícula) |
| 8 | Gerar relatório em `.txt` |
| 9 | Salvar dados agora |
| 0 | Salvar e sair |

Valores em reais devem ser digitados com ponto decimal (exemplo: `2500.50`).

## Regra de negócio: cálculo do salário líquido

Os parâmetros abaixo são simplificados, adotados para fins acadêmicos, e estão definidos como
constantes no início do `main.c`.

| Parâmetro | Valor |
|---|---|
| Vale-alimentação (para todos os funcionários) | R$ 450,00 |
| INSS | 8% sobre o salário-base |
| IRRF | 15% sobre a parte do salário-base que ultrapassa R$ 3.000,00 |
| Salário líquido mínimo | R$ 0,00 |

```text
liquido = salario_base + (beneficios + vale) - (descontos + INSS + IRRF)
```

Os campos "benefícios" e "descontos" informados no cadastro são valores adicionais, somados ao vale,
ao INSS e ao IRRF.

Limites de entrada: matrícula de 1 a 99999999; valores financeiros até R$ 10.000.000,00
(`MAX_VALOR_FINANCEIRO` no código).

## Estrutura de dados

A entidade principal é `Funcionario`, com matrícula, nome, cargo, departamento, salário-base,
benefícios, descontos, salário líquido e `char *observacoes`. As observações são alocadas
dinamicamente e podem ter qualquer tamanho.

O vetor de funcionários começa com capacidade 2 e dobra de tamanho com `realloc` quando enche. A
quantidade de registros e a capacidade são controladas separadamente. Na remoção, os registros
seguintes são deslocados para manter o vetor compacto.

## Formato do arquivo binário (`folha_salarios.dat`)

```text
[quantidade de registros: size_t]
Para cada registro:
  matricula (int)
  nome (100 bytes) | cargo (60 bytes) | departamento (60 bytes)
  salario_base | beneficios | descontos | salario_liquido (4 floats)
  tamanho das observacoes (size_t)
  texto das observacoes (sem o '\0')
```

O endereço do ponteiro `observacoes` nunca é gravado. Na leitura, o programa reserva memória,
lê os caracteres e acrescenta o `'\0'`. Como o texto tem tamanho variável, a consulta direta (opção 7)
lê a matrícula de cada registro e pula o restante com `fseek`, usando `ftell` para informar o offset.

A gravação é feita em `folha_salarios.tmp` e renomeada ao final, para não perder o arquivo anterior
se algo falhar. O arquivo de exemplo foi gerado no Codespaces (Linux, 64 bits); o formato depende
do tamanho de `size_t` da plataforma.

## Análise de memória

Executado com Valgrind por meio do script `src/executar_testes.sh`:

```bash
valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes ./programa < entrada_teste.txt
```

Cenários testados: cadastro com expansão do vetor, duplicidade, entradas inválidas, busca, edição,
ordenação, salvamento, consulta direta, relatório, remoção, segunda execução carregando o `.dat` e
fim da entrada no meio de um cadastro.

Resultado obtido nos três cenários:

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

Compilação sem avisos:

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

- `src/main.c`: código-fonte completo em arquivo único.
- `src/entrada_teste.txt`: sequência de entradas usada nos testes automatizados.
- `src/executar_testes.sh`: script que compila e executa os testes com Valgrind.
- `src/log_valgrind_execucao*.txt`: logs completos gerados pelo Valgrind.
- `exemplos/folha_salarios.dat`: arquivo binário de exemplo gerado pelo programa.
- `exemplos/relatorio_folha.txt`: relatório em texto gerado pela opção 8.
- `prints/`: capturas de tela da compilação, execução e análise de memória.

## Limitações conhecidas

- Nomes com acento podem desalinhar a tabela e a ordenação, que trabalham por byte.
- O cálculo de INSS e IRRF é simplificado e não segue as faixas reais.
- Os valores financeiros usam `float`; perto do limite máximo, os centavos perdem precisao.
- Se o arquivo `.dat` estiver corrompido, a gravação automática ao sair é ignorada para preservar o
  arquivo original; a opção 9 grava mesmo assim os dados que estiverem em memória.
