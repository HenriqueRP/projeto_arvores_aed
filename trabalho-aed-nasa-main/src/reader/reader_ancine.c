#define _POSIX_C_SOURCE 200809L
#include "reader_ancine.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/types.h>

#include "item_ancine.h"

// reader_ancine.c - leitura do CSV da ANCINE e montagem de ITEM_ANCINE.
//
// O registro completo e criado pelo TAD especifico da ANCINE. Depois, somente
// a chave selecionada e enviada ao ITEM generico que a arvore armazena.

#define NUM_CAMPOS 18
#define MAX_CABECALHO 64

// Remove espacos externos e aspas CSV, compactando aspas duplas escapadas.
static char *limpar_campo(char *campo) {
    if (campo == NULL) return NULL;
    while (isspace((unsigned char)*campo)) campo++;

    size_t tamanho = strlen(campo);
    while (tamanho > 0 && isspace((unsigned char)campo[tamanho - 1]))
        campo[--tamanho] = '\0';

    if (tamanho >= 2 && campo[0] == '"' && campo[tamanho - 1] == '"') {
        char *origem = campo + 1;
        char *destino = campo;
        char *fim = campo + tamanho - 1;
        while (origem < fim) {
            if (origem + 1 < fim && origem[0] == '"' && origem[1] == '"')
                origem++;
            *destino++ = *origem++;
        }
        *destino = '\0';
    }
    return campo;
}

// Divide uma linha CSV respeitando ponto e virgula dentro de campos entre aspas.
static size_t csv_dividir(char *linha, char **campos, size_t capacidade) {
    if (linha == NULL || campos == NULL || capacidade == 0) return 0;
    linha[strcspn(linha, "\r\n")] = '\0';

    size_t quantidade = 0;
    bool dentro = false;
    campos[quantidade++] = linha;

    for (char *p = linha; *p != '\0'; p++) {
        if (*p == '"') {
            if (dentro && p[1] == '"') p++;
            else dentro = !dentro;
        } else if (*p == ';' && !dentro) {
            if (quantidade == capacidade) return 0;
            *p = '\0';
            campos[quantidade++] = p + 1;
        }
    }
    if (dentro) return 0;

    for (size_t i = 0; i < quantidade; i++)
        campos[i] = limpar_campo(campos[i]);
    return quantidade;
}

// Localiza uma coluna sem depender da capitalizacao do cabecalho.
static int localizar_coluna(char **campos, size_t quantidade, const char *nome) {
    if (campos == NULL || nome == NULL) return -1;
    for (size_t i = 0; i < quantidade; i++) {
        if (strcasecmp(campos[i], nome) == 0) return (int)i;
    }
    return -1;
}

// Converte texto em inteiro, preservando INT_MIN para campo ausente.
static bool ler_int_opcional(const char *texto, int *saida) {
    if (texto == NULL || saida == NULL) return false;
    if (*texto == '\0') {
        *saida = INT_MIN;
        return true;
    }

    char *fim = NULL;
    errno = 0;
    long valor = strtol(texto, &fim, 10);
    if (fim == texto || *fim != '\0' || errno == ERANGE ||
        valor < INT_MIN || valor > INT_MAX) return false;
    *saida = (int)valor;
    return true;
}

// Converte decimal com virgula ou ponto; NAN representa campo ausente.
static bool ler_double_opcional(const char *texto, double *saida) {
    if (texto == NULL || saida == NULL) return false;
    if (*texto == '\0') {
        *saida = NAN;
        return true;
    }

    char *copia = malloc(strlen(texto) + 1);
    if (copia == NULL) return false;
    strcpy(copia, texto);
    for (char *p = copia; *p != '\0'; p++) {
        if (*p == ',') *p = '.';
    }

    char *fim = NULL;
    errno = 0;
    double valor = strtod(copia, &fim);
    bool valido = fim != copia && *fim == '\0' && errno != ERANGE && isfinite(valor);
    free(copia);
    if (!valido) return false;
    *saida = valor;
    return true;
}

// Interpreta os valores SIM/NAO do dataset sem confundir vazio com false.
static bool ler_bool_opcional(const char *texto, bool *valor, bool *valido) {
    if (texto == NULL || valor == NULL || valido == NULL) return false;
    *valor = false;
    *valido = false;
    if (*texto == '\0') return true;

    if (strcasecmp(texto, "SIM") == 0 || strcasecmp(texto, "YES") == 0) {
        *valor = true;
        *valido = true;
        return true;
    }
    if (strcasecmp(texto, "NAO") == 0 || strcmp(texto, "NÃO") == 0 ||
        strcmp(texto, "Não") == 0 || strcmp(texto, "não") == 0 ||
        strcasecmp(texto, "NO") == 0) {
        *valor = false;
        *valido = true;
        return true;
    }
    return false;
}

// Converte celulas vazias em NULL para o TAD manter ausencia de texto.
static const char *ou_nulo(const char *texto) {
    return texto == NULL || *texto == '\0' ? NULL : texto;
}

// Interpreta uma linha e cria o registro completo do TAD ANCINE.
static ITEM_ANCINE *item_da_linha(char **campos) {
    double duracao;
    int episodios, ano_inicial, ano_final;
    bool coproducao, coproducao_valida;

    if (!ler_double_opcional(campos[8], &duracao) ||
        !ler_int_opcional(campos[9], &episodios) ||
        !ler_int_opcional(campos[10], &ano_inicial) ||
        !ler_int_opcional(campos[11], &ano_final) ||
        !ler_bool_opcional(campos[13], &coproducao, &coproducao_valida))
        return NULL;

    return item_ancine_criar(
        ou_nulo(campos[0]), ou_nulo(campos[1]), ou_nulo(campos[2]),
        ou_nulo(campos[3]), ou_nulo(campos[4]), ou_nulo(campos[5]),
        ou_nulo(campos[6]), ou_nulo(campos[7]), duracao, episodios,
        ano_inicial, ano_final, ou_nulo(campos[12]), coproducao,
        coproducao_valida, ou_nulo(campos[14]), ou_nulo(campos[15]),
        ou_nulo(campos[16]), ou_nulo(campos[17]));
}

// Le sequencialmente o arquivo e insere chave e offset sem guardar o dataset.
bool reader_ancine_indexar(Estrutura *arvore, const Config *config,
                           MetricasIndexacao *metricas) {
    if (arvore == NULL || config == NULL || metricas == NULL) return false;

    FILE *arquivo = fopen(config_get_input(config), "rb");
    if (arquivo == NULL) {
        perror("Reader ANCINE: nao foi possivel abrir o CSV");
        return false;
    }

    char *linha = NULL;
    size_t capacidade_linha = 0;
    ssize_t lidos = getline(&linha, &capacidade_linha, arquivo);
    if (lidos < 0) {
        free(linha);
        fclose(arquivo);
        fprintf(stderr, "Reader ANCINE: arquivo vazio ou sem cabecalho.\n");
        return false;
    }

    char *colunas[MAX_CABECALHO];
    size_t n_colunas = csv_dividir(linha, colunas, MAX_CABECALHO);
    if (n_colunas != NUM_CAMPOS) {
        free(linha);
        fclose(arquivo);
        fprintf(stderr, "Reader ANCINE: cabecalho CSV invalido.\n");
        return false;
    }

    int indice_chave = localizar_coluna(colunas, n_colunas, config_get_key(config));
    if (indice_chave < 0 || !item_ancine_tem_campo(config_get_key(config))) {
        fprintf(stderr, "Reader ANCINE: coluna '%s' nao existe no dataset.\n",
                config_get_key(config));
        free(linha);
        fclose(arquivo);
        return false;
    }

    char *campos[NUM_CAMPOS];
    while (config_get_limit(config) <= 0 ||
           reader_metricas_input(metricas) < (size_t)config_get_limit(config)) {
        off_t offset = ftello(arquivo);
        if (offset < 0) break;

        lidos = getline(&linha, &capacidade_linha, arquivo);
        if (lidos < 0) break;
        reader_metricas_inc_input(metricas);

        if (csv_dividir(linha, campos, NUM_CAMPOS) != NUM_CAMPOS) {
            fprintf(stderr, "Reader ANCINE: registro %zu possui formato invalido.\n",
                    reader_metricas_input(metricas));
            continue;
        }

        ITEM_ANCINE *obra = item_da_linha(campos);
        if (obra == NULL) continue;

        char *chave = item_ancine_chave(obra, config_get_key(config));
        bool inserido = chave != NULL &&
                        estrutura_inserir(arvore, chave, (long long)offset);
        free(chave);
        item_ancine_apagar(&obra);

        if (!inserido) {
            free(linha);
            fclose(arquivo);
            fprintf(stderr, "Reader ANCINE: falha ao inserir registro %zu.\n",
                    reader_metricas_input(metricas));
            return false;
        }
        reader_metricas_inc_indexed(metricas);
    }

    bool sucesso = !ferror(arquivo);
    free(linha);
    fclose(arquivo);
    return sucesso;
}
