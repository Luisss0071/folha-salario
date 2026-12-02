/*
 * Projeto AV3 - Gerenciador de Folha de Salarios
 * Disciplina: Logica de Programacao II
 * Curso: Engenharia de Software
 * Data: Dezembro de 2026
 * Integrantes:
 *   Andre Gomes Costa
 *   Andre Gustavo Santos Pinho
 *   Andre Silva Carvalho
 *   Breno Pimentel Cardoso
 *   Luis Eduardo dos Santos Brandao
 * Descricao: Cadastro de funcionarios e folha de pagamento com menu em texto,
 *            vetor dinamico, arquivo binario e relatorio em .txt.
 */

/* 2. Bibliotecas e constantes */
#include <stdio.h>
#include <stdlib.h>

#define MAX_NOME 100
#define MAX_CARGO 60
#define MAX_DEPTO 60
#define CAPACIDADE_INICIAL 2

#define ARQUIVO_BINARIO "folha_salarios.dat"
#define ARQUIVO_TEMP "folha_salarios.tmp"
#define ARQUIVO_RELATORIO "relatorio_folha.txt"

#define MAX_MATRICULA 99999999
#define MAX_VALOR_FINANCEIRO 10000000.0f

#define ALIQUOTA_INSS 0.08f
#define ALIQUOTA_IRRF 0.15f
#define TETO_ISENCAO_IRRF 3000.00f
#define VALE_ALIMENTACAO 450.00f

/* 3. Definicao dos tipos */
typedef struct {
    int matricula;
    char nome[MAX_NOME];
    char cargo[MAX_CARGO];
    char departamento[MAX_DEPTO];
    float salario_base;
    float beneficios;
    float descontos;
    float salario_liquido;
    char *observacoes;
} Funcionario;

typedef int (*ComparadorFunc)(const Funcionario *, const Funcionario *);

/* 4. Prototipos das funcoes */
/* Utilitarios de string e caractere */
size_t meu_strlen(const char *s);
char minuscula(char c);
int meu_strcmp_icase(const char *s1, const char *s2);
int contem_substring_icase(const char *texto, const char *busca);
int eh_espaco_branco(char c);

/* Entrada e validacao */
void limpar_buffer(void);
int ler_string_segura(const char *prompt, char *destino, int tamanho_max, int obrigatorio);
char *ler_string_dinamica(const char *prompt, int *status_ok);
int ler_inteiro_nao_negativo(const char *prompt, int max_valor, int *status_ok);
float ler_float_nao_negativo(const char *prompt, float max_valor, int *status_ok);

/* Regra de negocio */
float calcular_inss(float base);
float calcular_irrf(float base);
void calcular_folha_funcionario(Funcionario *f);

/* Gerenciamento de memoria */
Funcionario *inicializar_vetor(size_t *capacidade);
int expandir_vetor_se_necessario(Funcionario **vetor, size_t *capacidade, size_t quantidade);
void liberar_memoria_total(Funcionario **vetor, size_t *quantidade, size_t *capacidade);

/* Operacoes CRUD e busca */
Funcionario *buscar_por_matricula(const Funcionario *vetor, size_t quantidade, int matricula);
void cadastrar_funcionario(Funcionario **vetor, size_t *quantidade, size_t *capacidade);
void listar_funcionarios(const Funcionario *vetor, size_t quantidade);
void buscar_funcionarios_menu(const Funcionario *vetor, size_t quantidade);
void editar_funcionario(Funcionario *vetor, size_t quantidade);
void remover_funcionario(Funcionario *vetor, size_t *quantidade);

/* Ordenacao e menus auxiliares */
int comparar_por_nome(const Funcionario *a, const Funcionario *b);
int comparar_por_salario_desc(const Funcionario *a, const Funcionario *b);
void ordenar_funcionarios(Funcionario *vetor, size_t quantidade, ComparadorFunc cmp);
void exibir_menu(void);
void menu_ordenar(Funcionario *vetor, size_t quantidade);

/* Persistencia e relatorios */
int gravar_registro(FILE *fp, const Funcionario *f);
int ler_registro(FILE *fp, Funcionario *f);
int salvar_dados_binario(const Funcionario *vetor, size_t quantidade);
int carregar_dados_binario(Funcionario **vetor, size_t *quantidade, size_t *capacidade);
int procurar_offset(FILE *fp, size_t total, int matricula, long *offset);
void consultar_registro_direto_arquivo(void);
void gerar_relatorio_texto(const Funcionario *vetor, size_t quantidade);

/* 5. Funcao principal */
int main(void) {
    size_t capacidade = 0;
    size_t quantidade = 0;
    Funcionario *equipe = inicializar_vetor(&capacidade);

    if (equipe == NULL) {
        fprintf(stderr, "Erro: falha na alocacao inicial de memoria.\n");
        return EXIT_FAILURE;
    }

    int carga_ok = carregar_dados_binario(&equipe, &quantidade, &capacidade);
    if (!carga_ok) {
        printf("Aviso: falha ao carregar '%s'. O arquivo original sera preservado ao sair.\n",
               ARQUIVO_BINARIO);
    }

    int opcao = -1;
    do {
        exibir_menu();
        int ok = 1;
        opcao = ler_inteiro_nao_negativo("Escolha uma opcao: ", 9, &ok);
        if (!ok) {
            opcao = 0;
        }

        switch (opcao) {
            case 1:
                cadastrar_funcionario(&equipe, &quantidade, &capacidade);
                break;
            case 2:
                listar_funcionarios(equipe, quantidade);
                break;
            case 3:
                buscar_funcionarios_menu(equipe, quantidade);
                break;
            case 4:
                editar_funcionario(equipe, quantidade);
                break;
            case 5:
                remover_funcionario(equipe, &quantidade);
                break;
            case 6:
                menu_ordenar(equipe, quantidade);
                break;
            case 7:
                consultar_registro_direto_arquivo();
                break;
            case 8:
                gerar_relatorio_texto(equipe, quantidade);
                break;
            case 9:
                if (salvar_dados_binario(equipe, quantidade)) {
                    carga_ok = 1;
                    printf("Dados salvos em '%s'.\n", ARQUIVO_BINARIO);
                } else {
                    printf("Falha ao salvar os dados.\n");
                }
                break;
            case 0:
                if (!carga_ok) {
                    printf("Gravacao automatica ignorada para nao sobrescrever arquivo com erro.\n");
                } else if (!salvar_dados_binario(equipe, quantidade)) {
                    printf("Nao foi possivel salvar. Os dados desta sessao serao perdidos.\n");
                }
                liberar_memoria_total(&equipe, &quantidade, &capacidade);
                printf("Sistema encerrado.\n");
                break;
            default:
                printf("Opcao invalida.\n");
        }
    } while (opcao != 0);

    return EXIT_SUCCESS;
}

/* 6. Implementacao das funcoes */

/* Utilitarios de string e caractere */

size_t meu_strlen(const char *s) {
    if (s == NULL) return 0;
    size_t tam = 0;
    while (s[tam] != '\0') {
        tam++;
    }
    return tam;
}

char minuscula(char c) {
    if (c >= 'A' && c <= 'Z') {
        return (char)(c + ('a' - 'A'));
    }
    return c;
}

int meu_strcmp_icase(const char *s1, const char *s2) {
    if (s1 == NULL && s2 == NULL) return 0;
    if (s1 == NULL) return -1;
    if (s2 == NULL) return 1;

    size_t i = 0;
    while (s1[i] != '\0' && s2[i] != '\0') {
        unsigned char c1 = (unsigned char)minuscula(s1[i]);
        unsigned char c2 = (unsigned char)minuscula(s2[i]);
        if (c1 != c2) {
            return (int)c1 - (int)c2;
        }
        i++;
    }
    return (int)(unsigned char)minuscula(s1[i]) - (int)(unsigned char)minuscula(s2[i]);
}

int contem_substring_icase(const char *texto, const char *busca) {
    if (texto == NULL || busca == NULL) return 0;
    if (*busca == '\0') return 1;

    for (const char *p = texto; *p != '\0'; p++) {
        const char *t = p;
        const char *b = busca;
        while (*b != '\0' && minuscula(*t) == minuscula(*b)) {
            t++;
            b++;
        }
        if (*b == '\0') {
            return 1;
        }
    }
    return 0;
}

int eh_espaco_branco(char c) {
    return (c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f');
}

/* Entrada e validacao */

void limpar_buffer(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

int ler_string_segura(const char *prompt, char *destino, int tamanho_max, int obrigatorio) {
    if (destino == NULL || tamanho_max <= 1) return 0;

    while (1) {
        /* Zera todo o vetor antes da leitura para nao gravar lixo de memoria no .dat */
        for (int i = 0; i < tamanho_max; i++) {
            destino[i] = '\0';
        }

        printf("%s", prompt);
        if (fgets(destino, tamanho_max, stdin) == NULL) {
            destino[0] = '\0';
            return 0;
        }

        size_t len = meu_strlen(destino);
        if (len > 0 && destino[len - 1] == '\n') {
            destino[len - 1] = '\0';
        } else {
            limpar_buffer();
        }

        int apenas_espacos = 1;
        for (size_t i = 0; destino[i] != '\0'; i++) {
            if (!eh_espaco_branco(destino[i])) {
                apenas_espacos = 0;
                break;
            }
        }

        if (obrigatorio && (meu_strlen(destino) == 0 || apenas_espacos)) {
            printf("Campo obrigatorio. Informe um texto valido.\n");
        } else {
            return 1;
        }
    }
}

char *ler_string_dinamica(const char *prompt, int *status_ok) {
    size_t cap = 32;
    size_t len = 0;
    char *buf = (char *)malloc(cap);
    if (buf == NULL) {
        if (status_ok != NULL) *status_ok = 0;
        return NULL;
    }

    printf("%s", prompt);
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {
        if (len + 1 >= cap) {
            size_t nova_cap = cap * 2;
            char *temp = (char *)realloc(buf, nova_cap);
            if (temp == NULL) {
                free(buf);
                limpar_buffer();
                if (status_ok != NULL) *status_ok = 0;
                return NULL;
            }
            buf = temp;
            cap = nova_cap;
        }
        buf[len++] = (char)ch;
    }

    if (ch == EOF && len == 0) {
        free(buf);
        if (status_ok != NULL) *status_ok = 0;
        return NULL;
    }

    buf[len] = '\0';
    if (status_ok != NULL) *status_ok = 1;
    return buf;
}

int ler_inteiro_nao_negativo(const char *prompt, int max_valor, int *status_ok) {
    char linha[64];

    while (1) {
        printf("%s", prompt);
        if (fgets(linha, sizeof(linha), stdin) == NULL) {
            if (status_ok != NULL) *status_ok = 0;
            return 0;
        }

        size_t len = meu_strlen(linha);
        if (len > 0 && linha[len - 1] != '\n' && !feof(stdin)) {
            limpar_buffer();
            printf("Entrada muito longa. Digite um inteiro entre 0 e %d.\n", max_valor);
            continue;
        }

        char *p = linha;
        while (eh_espaco_branco(*p)) p++;
        if (*p == '\0' || *p == '-') {
            printf("Entrada invalida. Digite um inteiro entre 0 e %d.\n", max_valor);
            continue;
        }

        char *fim = NULL;
        long val = strtol(p, &fim, 10);
        while (eh_espaco_branco(*fim)) fim++;

        if (fim != p && *fim == '\0' && val >= 0 && val <= (long)max_valor) {
            if (status_ok != NULL) *status_ok = 1;
            return (int)val;
        }
        printf("Valor invalido ou fora do limite (0 a %d).\n", max_valor);
    }
}

float ler_float_nao_negativo(const char *prompt, float max_valor, int *status_ok) {
    char linha[64];

    while (1) {
        printf("%s", prompt);
        if (fgets(linha, sizeof(linha), stdin) == NULL) {
            if (status_ok != NULL) *status_ok = 0;
            return 0.0f;
        }

        size_t len = meu_strlen(linha);
        if (len > 0 && linha[len - 1] != '\n' && !feof(stdin)) {
            limpar_buffer();
            printf("Entrada muito longa. Use ponto decimal (ex: 1500.50).\n");
            continue;
        }

        char *p = linha;
        while (eh_espaco_branco(*p)) p++;
        if (*p == '\0' || *p == '-') {
            printf("Valor invalido. Digite um numero >= 0 usando ponto decimal.\n");
            continue;
        }

        char *fim = NULL;
        float val = strtof(p, &fim);
        while (eh_espaco_branco(*fim)) fim++;

        if (fim != p && *fim == '\0' && val >= 0.0f && val <= max_valor) {
            if (status_ok != NULL) *status_ok = 1;
            return val;
        }
        printf("Valor invalido ou acima do limite (%.2f). Use ponto decimal.\n", max_valor);
    }
}

/* Regra de negocio */

float calcular_inss(float base) {
    return base * ALIQUOTA_INSS;
}

float calcular_irrf(float base) {
    if (base > TETO_ISENCAO_IRRF) {
        return (base - TETO_ISENCAO_IRRF) * ALIQUOTA_IRRF;
    }
    return 0.0f;
}

void calcular_folha_funcionario(Funcionario *f) {
    if (f == NULL) return;

    float total_beneficios = f->beneficios + VALE_ALIMENTACAO;
    /* INSS de 8% sobre a base e IRRF de 15% sobre o excedente de R$ 3000.00 */
    float total_descontos = f->descontos + calcular_inss(f->salario_base) + calcular_irrf(f->salario_base);

    f->salario_liquido = f->salario_base + total_beneficios - total_descontos;
    if (f->salario_liquido < 0.0f) {
        f->salario_liquido = 0.0f;
    }
}

/* Gerenciamento de memoria */

Funcionario *inicializar_vetor(size_t *capacidade) {
    if (capacidade == NULL) return NULL;
    Funcionario *vetor = (Funcionario *)calloc(CAPACIDADE_INICIAL, sizeof(Funcionario));
    if (vetor != NULL) {
        *capacidade = CAPACIDADE_INICIAL;
    }
    return vetor;
}

int expandir_vetor_se_necessario(Funcionario **vetor, size_t *capacidade, size_t quantidade) {
    if (vetor == NULL || *vetor == NULL || capacidade == NULL) return 0;

    if (quantidade >= *capacidade) {
        size_t nova_capacidade = (*capacidade) * 2;
        /* Ponteiro temporario preserva o bloco original caso realloc falhe */
        Funcionario *temp = (Funcionario *)realloc(*vetor, nova_capacidade * sizeof(Funcionario));
        if (temp == NULL) {
            fprintf(stderr, "Erro: falha ao expandir memoria. Dados existentes preservados.\n");
            return 0;
        }
        *vetor = temp;
        *capacidade = nova_capacidade;
    }
    return 1;
}

void liberar_memoria_total(Funcionario **vetor, size_t *quantidade, size_t *capacidade) {
    if (vetor == NULL || *vetor == NULL) return;

    for (size_t i = 0; i < *quantidade; i++) {
        free((*vetor)[i].observacoes);
        (*vetor)[i].observacoes = NULL;
    }

    free(*vetor);
    *vetor = NULL;
    *quantidade = 0;
    *capacidade = 0;
}

/* Operacoes CRUD e busca */

Funcionario *buscar_por_matricula(const Funcionario *vetor, size_t quantidade, int matricula) {
    if (vetor == NULL || quantidade == 0) return NULL;

    for (size_t i = 0; i < quantidade; i++) {
        const Funcionario *atual = (vetor + i);
        if (atual->matricula == matricula) {
            /* Cast seguro para permitir reutilizacao tanto em leitura quanto em edicao/remocao */
            return (Funcionario *)atual;
        }
    }
    return NULL;
}

void cadastrar_funcionario(Funcionario **vetor, size_t *quantidade, size_t *capacidade) {
    if (vetor == NULL || *vetor == NULL || quantidade == NULL || capacidade == NULL) return;

    int ok = 1;
    int mat = ler_inteiro_nao_negativo("\nMatricula (1 a 99999999): ", MAX_MATRICULA, &ok);
    if (!ok) return;
    if (mat == 0) {
        printf("Matricula deve ser maior que zero.\n");
        return;
    }
    if (buscar_por_matricula(*vetor, *quantidade, mat) != NULL) {
        printf("Matricula %d ja cadastrada.\n", mat);
        return;
    }

    Funcionario novo;
    novo.matricula = mat;
    novo.observacoes = NULL;

    if (!ler_string_segura("Nome completo: ", novo.nome, MAX_NOME, 1) ||
        !ler_string_segura("Cargo: ", novo.cargo, MAX_CARGO, 1) ||
        !ler_string_segura("Departamento: ", novo.departamento, MAX_DEPTO, 1)) {
        printf("Cadastro cancelado.\n");
        return;
    }

    novo.salario_base = ler_float_nao_negativo("Salario-base (R$): ", MAX_VALOR_FINANCEIRO, &ok);
    if (!ok) { printf("Cadastro cancelado.\n"); return; }

    novo.beneficios = ler_float_nao_negativo("Beneficios adicionais (R$): ", MAX_VALOR_FINANCEIRO, &ok);
    if (!ok) { printf("Cadastro cancelado.\n"); return; }

    novo.descontos = ler_float_nao_negativo("Descontos adicionais (R$): ", MAX_VALOR_FINANCEIRO, &ok);
    if (!ok) { printf("Cadastro cancelado.\n"); return; }

    novo.observacoes = ler_string_dinamica("Observacoes (Enter para vazio): ", &ok);
    if (!ok || novo.observacoes == NULL) {
        free(novo.observacoes);
        printf("Cadastro cancelado.\n");
        return;
    }

    if (!expandir_vetor_se_necessario(vetor, capacidade, *quantidade)) {
        free(novo.observacoes);
        return;
    }

    calcular_folha_funcionario(&novo);
    (*vetor)[*quantidade] = novo;
    (*quantidade)++;

    printf("Funcionario cadastrado. Salario liquido: R$ %.2f\n", novo.salario_liquido);
}

void listar_funcionarios(const Funcionario *vetor, size_t quantidade) {
    if (vetor == NULL || quantidade == 0) {
        printf("\nNenhum funcionario cadastrado.\n");
        return;
    }

    printf("\n%-8s | %-22s | %-15s | %-12s | %-11s | %-11s\n",
           "MAT.", "NOME", "CARGO", "DEPTO", "SAL. BASE", "SAL. LIQ.");
    printf("-------------------------------------------------------------------------------------------\n");

    const Funcionario *p = vetor;
    const Funcionario *fim = vetor + quantidade;
    while (p < fim) {
        printf("%-8d | %-22.22s | %-15.15s | %-12.12s | R$ %8.2f | R$ %8.2f\n",
               p->matricula, p->nome, p->cargo, p->departamento,
               p->salario_base, p->salario_liquido);
        if (p->observacoes != NULL && meu_strlen(p->observacoes) > 0) {
            printf("         Obs: %s\n", p->observacoes);
        }
        p++;
    }
    printf("Total de registros: %zu\n", quantidade);
}

void buscar_funcionarios_menu(const Funcionario *vetor, size_t quantidade) {
    if (vetor == NULL || quantidade == 0) {
        printf("\nBase de dados vazia.\n");
        return;
    }

    int ok = 1;
    int tipo = ler_inteiro_nao_negativo("\nBuscar por: (1) Matricula | (2) Trecho do nome: ", 2, &ok);
    if (!ok) return;

    if (tipo == 1) {
        int mat = ler_inteiro_nao_negativo("Matricula: ", MAX_MATRICULA, &ok);
        if (!ok) return;

        Funcionario *f = buscar_por_matricula(vetor, quantidade, mat);
        if (f == NULL) {
            printf("Matricula %d nao encontrada.\n", mat);
            return;
        }
        printf("\nMatricula: %d | Nome: %s | Cargo: %s | Depto: %s\n",
               f->matricula, f->nome, f->cargo, f->departamento);
        printf("Base: R$ %.2f | Vale: R$ %.2f | Benef. Extras: R$ %.2f\n",
               f->salario_base, VALE_ALIMENTACAO, f->beneficios);
        printf("INSS: R$ %.2f | IRRF: R$ %.2f | Desc. Extras: R$ %.2f | Liquido: R$ %.2f\n",
               calcular_inss(f->salario_base), calcular_irrf(f->salario_base),
               f->descontos, f->salario_liquido);
        printf("Observacoes: %s\n",
               (f->observacoes != NULL && meu_strlen(f->observacoes) > 0) ? f->observacoes : "Nenhuma");
    } else if (tipo == 2) {
        char termo[MAX_NOME];
        if (!ler_string_segura("Trecho do nome: ", termo, MAX_NOME, 1)) return;

        int achou = 0;
        const Funcionario *fim = vetor + quantidade;
        for (const Funcionario *p = vetor; p < fim; p++) {
            if (contem_substring_icase(p->nome, termo)) {
                printf("- [%d] %s (%s) - Liquido: R$ %.2f\n",
                       p->matricula, p->nome, p->cargo, p->salario_liquido);
                achou++;
            }
        }
        if (achou == 0) {
            printf("Nenhum funcionario encontrado com '%s'.\n", termo);
        }
    } else {
        printf("Opcao invalida.\n");
    }
}

void editar_funcionario(Funcionario *vetor, size_t quantidade) {
    if (vetor == NULL || quantidade == 0) {
        printf("\nNenhum registro disponivel.\n");
        return;
    }

    int ok = 1;
    int mat = ler_inteiro_nao_negativo("\nMatricula do funcionario a editar: ", MAX_MATRICULA, &ok);
    if (!ok) return;

    Funcionario *f = buscar_por_matricula(vetor, quantidade, mat);
    if (f == NULL) {
        printf("Matricula %d nao encontrada.\n", mat);
        return;
    }

    /* Leitura em copia local para nao corromper o registro caso ocorra EOF */
    Funcionario temp = *f;
    temp.observacoes = NULL;

    printf("Editando '%s':\n", f->nome);
    if (!ler_string_segura("Novo nome: ", temp.nome, MAX_NOME, 1) ||
        !ler_string_segura("Novo cargo: ", temp.cargo, MAX_CARGO, 1) ||
        !ler_string_segura("Novo departamento: ", temp.departamento, MAX_DEPTO, 1)) {
        printf("Edicao cancelada.\n");
        return;
    }

    temp.salario_base = ler_float_nao_negativo("Novo salario-base (R$): ", MAX_VALOR_FINANCEIRO, &ok);
    if (!ok) { printf("Edicao cancelada.\n"); return; }

    temp.beneficios = ler_float_nao_negativo("Novos beneficios adicionais (R$): ", MAX_VALOR_FINANCEIRO, &ok);
    if (!ok) { printf("Edicao cancelada.\n"); return; }

    temp.descontos = ler_float_nao_negativo("Novos descontos adicionais (R$): ", MAX_VALOR_FINANCEIRO, &ok);
    if (!ok) { printf("Edicao cancelada.\n"); return; }

    temp.observacoes = ler_string_dinamica("Novas observacoes (Enter para vazio): ", &ok);
    if (!ok || temp.observacoes == NULL) {
        free(temp.observacoes);
        printf("Edicao cancelada.\n");
        return;
    }

    free(f->observacoes);
    calcular_folha_funcionario(&temp);
    *f = temp;
    printf("Registro atualizado. Novo salario liquido: R$ %.2f\n", f->salario_liquido);
}

void remover_funcionario(Funcionario *vetor, size_t *quantidade) {
    if (vetor == NULL || quantidade == NULL || *quantidade == 0) {
        printf("\nNenhum registro para remover.\n");
        return;
    }

    int ok = 1;
    int mat = ler_inteiro_nao_negativo("\nMatricula do funcionario a remover: ", MAX_MATRICULA, &ok);
    if (!ok) return;

    Funcionario *f = buscar_por_matricula(vetor, *quantidade, mat);
    if (f == NULL) {
        printf("Matricula %d nao encontrada.\n", mat);
        return;
    }

    size_t indice = (size_t)(f - vetor);
    free(vetor[indice].observacoes);

    /* Compactacao do vetor deslocando registros posteriores para a esquerda */
    for (size_t i = indice; i < (*quantidade) - 1; i++) {
        vetor[i] = vetor[i + 1];
    }

    (*quantidade)--;
    /* Anula o ponteiro copiado na posicao liberada para evitar ponteiro pendente */
    vetor[*quantidade].observacoes = NULL;
    printf("Funcionario %d removido.\n", mat);
}

/* Ordenacao e menus auxiliares */

int comparar_por_nome(const Funcionario *a, const Funcionario *b) {
    if (a == NULL || b == NULL) return 0;
    return meu_strcmp_icase(a->nome, b->nome);
}

int comparar_por_salario_desc(const Funcionario *a, const Funcionario *b) {
    if (a == NULL || b == NULL) return 0;
    if (b->salario_liquido > a->salario_liquido) return 1;
    if (b->salario_liquido < a->salario_liquido) return -1;
    return 0;
}

void ordenar_funcionarios(Funcionario *vetor, size_t quantidade, ComparadorFunc cmp) {
    if (vetor == NULL || cmp == NULL || quantidade < 2) return;

    for (size_t i = 0; i < quantidade - 1; i++) {
        for (size_t j = 0; j < quantidade - i - 1; j++) {
            if (cmp(&vetor[j], &vetor[j + 1]) > 0) {
                Funcionario temp = vetor[j];
                vetor[j] = vetor[j + 1];
                vetor[j + 1] = temp;
            }
        }
    }
}

void exibir_menu(void) {
    printf("\n--- FOLHA DE SALARIOS ---\n");
    printf("1. Cadastrar funcionario\n");
    printf("2. Listar funcionarios\n");
    printf("3. Buscar funcionario\n");
    printf("4. Editar funcionario\n");
    printf("5. Remover funcionario\n");
    printf("6. Ordenar registros\n");
    printf("7. Consultar registro no arquivo binario\n");
    printf("8. Gerar relatorio em .txt\n");
    printf("9. Salvar dados agora\n");
    printf("0. Salvar e sair\n");
}

void menu_ordenar(Funcionario *vetor, size_t quantidade) {
    if (vetor == NULL || quantidade < 2) {
        printf("\nCadastre ao menos 2 funcionarios para ordenar.\n");
        return;
    }

    int ok = 1;
    int crit = ler_inteiro_nao_negativo("Ordenar por: (1) Nome A-Z | (2) Maior salario liquido: ", 2, &ok);
    if (!ok) return;

    if (crit == 1) {
        ordenar_funcionarios(vetor, quantidade, comparar_por_nome);
        printf("Registros ordenados por nome.\n");
    } else if (crit == 2) {
        ordenar_funcionarios(vetor, quantidade, comparar_por_salario_desc);
        printf("Registros ordenados por salario liquido.\n");
    } else {
        printf("Criterio invalido.\n");
    }
}

/* Persistencia e relatorios */

/* Grava campos fixos e depois tamanho + texto de observacoes (nunca grava endereco de ponteiro) */
int gravar_registro(FILE *fp, const Funcionario *f) {
    if (fp == NULL || f == NULL) return 0;

    if (fwrite(&f->matricula, sizeof(int), 1, fp) != 1 ||
        fwrite(f->nome, 1, MAX_NOME, fp) != MAX_NOME ||
        fwrite(f->cargo, 1, MAX_CARGO, fp) != MAX_CARGO ||
        fwrite(f->departamento, 1, MAX_DEPTO, fp) != MAX_DEPTO ||
        fwrite(&f->salario_base, sizeof(float), 1, fp) != 1 ||
        fwrite(&f->beneficios, sizeof(float), 1, fp) != 1 ||
        fwrite(&f->descontos, sizeof(float), 1, fp) != 1 ||
        fwrite(&f->salario_liquido, sizeof(float), 1, fp) != 1) {
        return 0;
    }

    size_t len_obs = (f->observacoes != NULL) ? meu_strlen(f->observacoes) : 0;
    if (fwrite(&len_obs, sizeof(size_t), 1, fp) != 1) return 0;
    if (len_obs > 0 && fwrite(f->observacoes, 1, len_obs, fp) != len_obs) return 0;

    return 1;
}

int ler_registro(FILE *fp, Funcionario *f) {
    if (fp == NULL || f == NULL) return 0;
    f->observacoes = NULL;

    if (fread(&f->matricula, sizeof(int), 1, fp) != 1 ||
        fread(f->nome, 1, MAX_NOME, fp) != MAX_NOME ||
        fread(f->cargo, 1, MAX_CARGO, fp) != MAX_CARGO ||
        fread(f->departamento, 1, MAX_DEPTO, fp) != MAX_DEPTO ||
        fread(&f->salario_base, sizeof(float), 1, fp) != 1 ||
        fread(&f->beneficios, sizeof(float), 1, fp) != 1 ||
        fread(&f->descontos, sizeof(float), 1, fp) != 1 ||
        fread(&f->salario_liquido, sizeof(float), 1, fp) != 1) {
        return 0;
    }

    size_t len_obs = 0;
    if (fread(&len_obs, sizeof(size_t), 1, fp) != 1) return 0;

    f->observacoes = (char *)malloc(len_obs + 1);
    if (f->observacoes == NULL) return 0;

    if (len_obs > 0 && fread(f->observacoes, 1, len_obs, fp) != len_obs) {
        free(f->observacoes);
        f->observacoes = NULL;
        return 0;
    }
    f->observacoes[len_obs] = '\0';
    return 1;
}

int salvar_dados_binario(const Funcionario *vetor, size_t quantidade) {
    /* Grava em arquivo temporario e renomeia ao final para evitar perda de dados */
    FILE *fp = fopen(ARQUIVO_TEMP, "wb");
    if (fp == NULL) {
        perror("Erro ao abrir arquivo temporario");
        return 0;
    }

    if (fwrite(&quantidade, sizeof(size_t), 1, fp) != 1) {
        fclose(fp);
        remove(ARQUIVO_TEMP);
        return 0;
    }

    for (size_t i = 0; i < quantidade; i++) {
        if (!gravar_registro(fp, &vetor[i])) {
            fclose(fp);
            remove(ARQUIVO_TEMP);
            return 0;
        }
    }

    if (fclose(fp) != 0) {
        remove(ARQUIVO_TEMP);
        return 0;
    }

    if (rename(ARQUIVO_TEMP, ARQUIVO_BINARIO) != 0) {
        remove(ARQUIVO_BINARIO);
        if (rename(ARQUIVO_TEMP, ARQUIVO_BINARIO) != 0) {
            perror("Erro ao atualizar arquivo binario");
            return 0;
        }
    }
    return 1;
}

int carregar_dados_binario(Funcionario **vetor, size_t *quantidade, size_t *capacidade) {
    if (vetor == NULL || *vetor == NULL || quantidade == NULL || capacidade == NULL) return 0;

    FILE *fp = fopen(ARQUIVO_BINARIO, "rb");
    if (fp == NULL) {
        printf("Arquivo '%s' nao encontrado. Iniciando base vazia.\n", ARQUIVO_BINARIO);
        return 1;
    }

    size_t total = 0;
    if (fread(&total, sizeof(size_t), 1, fp) != 1) {
        fclose(fp);
        return 0;
    }

    for (size_t i = 0; i < total; i++) {
        if (!expandir_vetor_se_necessario(vetor, capacidade, *quantidade)) {
            fclose(fp);
            return 0;
        }
        Funcionario f;
        if (!ler_registro(fp, &f)) {
            fclose(fp);
            return 0;
        }
        (*vetor)[*quantidade] = f;
        (*quantidade)++;
    }

    fclose(fp);
    printf("Carregados %zu registro(s) de '%s'.\n", *quantidade, ARQUIVO_BINARIO);
    return 1;
}

/* Localiza o offset em bytes de uma matricula sem carregar o vetor na memoria */
int procurar_offset(FILE *fp, size_t total, int matricula, long *offset) {
    if (fp == NULL || offset == NULL) return 0;

    long salto_fixo = (long)(MAX_NOME + MAX_CARGO + MAX_DEPTO + 4 * sizeof(float));

    for (size_t i = 0; i < total; i++) {
        long pos = ftell(fp);
        int mat_lida = 0;
        if (pos < 0 || fread(&mat_lida, sizeof(int), 1, fp) != 1) {
            return 0;
        }
        if (mat_lida == matricula) {
            *offset = pos;
            return 1;
        }

        if (fseek(fp, salto_fixo, SEEK_CUR) != 0) return 0;
        size_t len_obs = 0;
        if (fread(&len_obs, sizeof(size_t), 1, fp) != 1) return 0;
        if (fseek(fp, (long)len_obs, SEEK_CUR) != 0) return 0;
    }
    return 0;
}

void consultar_registro_direto_arquivo(void) {
    printf("\nAviso: esta consulta le apenas os dados ja salvos em '%s'.\n", ARQUIVO_BINARIO);
    FILE *fp = fopen(ARQUIVO_BINARIO, "rb");
    if (fp == NULL) {
        printf("Arquivo binario nao encontrado.\n");
        return;
    }

    size_t total = 0;
    if (fread(&total, sizeof(size_t), 1, fp) != 1 || total == 0) {
        printf("Nenhum registro gravado em disco.\n");
        fclose(fp);
        return;
    }

    int ok = 1;
    int alvo = ler_inteiro_nao_negativo("Matricula a consultar no arquivo: ", MAX_MATRICULA, &ok);
    long offset = 0;

    if (ok && procurar_offset(fp, total, alvo, &offset)) {
        Funcionario f;
        if (fseek(fp, offset, SEEK_SET) == 0 && ler_registro(fp, &f)) {
            printf("Encontrado no offset %ld bytes: [%d] %s | %s | Liquido: R$ %.2f\n",
                   offset, f.matricula, f.nome, f.cargo, f.salario_liquido);
            free(f.observacoes);
        } else {
            printf("Registro corrompido no arquivo.\n");
        }
    } else if (ok) {
        printf("Matricula %d nao encontrada no arquivo.\n", alvo);
    }

    fclose(fp);
}

void gerar_relatorio_texto(const Funcionario *vetor, size_t quantidade) {
    FILE *fp = fopen(ARQUIVO_RELATORIO, "w");
    if (fp == NULL) {
        perror("Erro ao criar relatorio");
        return;
    }

    fprintf(fp, "RELATORIO CONSOLIDADO - FOLHA DE SALARIOS\n\n");
    if (vetor == NULL || quantidade == 0) {
        fprintf(fp, "Nenhum funcionario cadastrado.\n");
        fclose(fp);
        printf("Relatorio vazio gerado em '%s'.\n", ARQUIVO_RELATORIO);
        return;
    }

    fprintf(fp, "%-8s | %-20s | %-10s | %-10s | %-10s | %-10s\n",
            "MAT.", "NOME", "BASE", "BENEF.", "DESC.", "LIQUIDO");
    fprintf(fp, "--------------------------------------------------------------------------------\n");

    float soma_base = 0.0f, soma_benef = 0.0f, soma_desc = 0.0f, soma_liq = 0.0f;

    for (size_t i = 0; i < quantidade; i++) {
        const Funcionario *f = &vetor[i];
        float benef_tot = f->beneficios + VALE_ALIMENTACAO;
        float desc_tot = f->descontos + calcular_inss(f->salario_base) + calcular_irrf(f->salario_base);

        fprintf(fp, "%-8d | %-20.20s | %10.2f | %10.2f | %10.2f | %10.2f\n",
                f->matricula, f->nome, f->salario_base, benef_tot, desc_tot, f->salario_liquido);

        soma_base += f->salario_base;
        soma_benef += benef_tot;
        soma_desc += desc_tot;
        soma_liq += f->salario_liquido;
    }

    fprintf(fp, "--------------------------------------------------------------------------------\n");
    fprintf(fp, "Total funcionarios: %zu\n", quantidade);
    fprintf(fp, "Total salario-base: R$ %.2f\n", soma_base);
    fprintf(fp, "Total beneficios:   R$ %.2f (inclui vale de R$ %.2f/func.)\n", soma_benef, VALE_ALIMENTACAO);
    fprintf(fp, "Total descontos:    R$ %.2f (inclui INSS %.0f%% e IRRF %.0f%% > %.0f)\n",
            soma_desc, ALIQUOTA_INSS * 100.0f, ALIQUOTA_IRRF * 100.0f, TETO_ISENCAO_IRRF);
    fprintf(fp, "Total folha liq.:   R$ %.2f\n", soma_liq);
    fprintf(fp, "Media salarial:     R$ %.2f\n", soma_liq / (float)quantidade);

    fclose(fp);
    printf("Relatorio gerado em '%s'.\n", ARQUIVO_RELATORIO);
}