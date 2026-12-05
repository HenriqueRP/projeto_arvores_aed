#define _POSIX_C_SOURCE 200809L
#include "reader_nasa.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/types.h>

#include "item_nasa.h"

// reader_nasa.c - leitura do CSV da NASA e montagem de ITEM_NASA.
//
// O registro completo e criado pelo TAD especifico da NASA. Depois, somente
// a chave selecionada e enviada ao ITEM generico que a arvore armazena.

#define NUM_CAMPOS 20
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

// Divide uma linha CSV respeitando virgulas dentro de campos entre aspas.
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
        } else if (*p == ',' && !dentro) {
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

// Localiza uma coluna pelo nome presente no cabecalho.
static int localizar_coluna(char **campos, size_t quantidade, const char *nome) {
    if (campos == NULL || nome == NULL) return -1;
    for (size_t i = 0; i < quantidade; i++) {
        if (strcmp(campos[i], nome) == 0) return (int)i;
    }
    return -1;
}

// Converte texto em inteiro, rejeitando celulas vazias e valores parciais.
static bool ler_int(const char *texto, int *saida) {
    if (texto == NULL || saida == NULL || *texto == '\0') return false;
    char *fim = NULL;
    errno = 0;
    long valor = strtol(texto, &fim, 10);
    if (fim == texto || *fim != '\0' || errno == ERANGE ||
        valor < INT_MIN || valor > INT_MAX) return false;
    *saida = (int)valor;
    return true;
}

// Converte texto em double, rejeitando celulas vazias e valores parciais.
static bool ler_double(const char *texto, double *saida) {
    if (texto == NULL || saida == NULL || *texto == '\0') return false;
    char *fim = NULL;
    errno = 0;
    double valor = strtod(texto, &fim);
    if (fim == texto || *fim != '\0' || errno == ERANGE || !isfinite(valor))
        return false;
    *saida = valor;
    return true;
}

// Interpreta os booleanos do CSV sem confundir vazio com false.
static bool ler_bool(const char *texto, bool *saida) {
    if (texto == NULL || saida == NULL) return false;
    if (strcasecmp(texto, "true") == 0) {
        *saida = true;
        return true;
    }
    if (strcasecmp(texto, "false") == 0) {
        *saida = false;
        return true;
    }
    return false;
}

// Converte celulas vazias em NULL para o TAD manter ausencia de texto.
static const char *ou_nulo(const char *texto) {
    return texto == NULL || *texto == '\0' ? NULL : texto;
}

// Interpreta uma linha e cria o registro completo do TAD NASA.
static ITEM_NASA *item_da_linha(char **campos) {
    int ano, mes, dias, nivel;
    double distancia, velocidade, magnitude = NAN, risco;

    if (!ler_int(campos[3], &ano) || !ler_int(campos[4], &mes) ||
        !ler_double(campos[5], &distancia) ||
        !ler_double(campos[6], &velocidade) ||
        (*campos[7] != '\0' && !ler_double(campos[7], &magnitude)) ||
        !ler_int(campos[8], &dias) || !ler_double(campos[11], &risco) ||
        !ler_int(campos[12], &nivel)) return NULL;

    double impacto = NAN, torino = NAN, palermo = NAN, diametro = NAN;
    bool passado = false, futuro = false, sentry = false;
    bool passado_valido = false, futuro_valido = false, sentry_valido = false;

    if ((*campos[9] != '\0' && !ler_bool(campos[9], &passado)) ||
        (*campos[10] != '\0' && !ler_bool(campos[10], &futuro)) ||
        (*campos[15] != '\0' && !ler_bool(campos[15], &sentry))) return NULL;

    passado_valido = *campos[9] != '\0';
    futuro_valido = *campos[10] != '\0';
    sentry_valido = *campos[15] != '\0';

    if ((*campos[16] != '\0' && !ler_double(campos[16], &impacto)) ||
        (*campos[17] != '\0' && !ler_double(campos[17], &torino)) ||
        (*campos[18] != '\0' && !ler_double(campos[18], &palermo)) ||
        (*campos[19] != '\0' && !ler_double(campos[19], &diametro))) return NULL;

    return item_nasa_criar(
        ou_nulo(campos[0]), ou_nulo(campos[1]), ou_nulo(campos[2]),
        ano, mes, distancia, velocidade, magnitude, dias,
        passado, passado_valido, futuro, futuro_valido, risco, nivel,
        ou_nulo(campos[13]), ou_nulo(campos[14]), sentry, sentry_valido,
        impacto, torino, palermo, diametro);
}

// Le sequencialmente o arquivo e insere chave e offset sem guardar o dataset.
bool reader_nasa_indexar(Estrutura *arvore, const Config *config,
                         MetricasIndexacao *metricas) {
    if (arvore == NULL || config == NULL || metricas == NULL) return false;

    FILE *arquivo = fopen(config_get_input(config), "rb");
    if (arquivo == NULL) {
        perror("Reader NASA: nao foi possivel abrir o CSV");
        return false;
    }

    char *linha = NULL;
    size_t capacidade_linha = 0;
    ssize_t lidos = getline(&linha, &capacidade_linha, arquivo);
    if (lidos < 0) {
        free(linha);
        fclose(arquivo);
        fprintf(stderr, "Reader NASA: arquivo vazio ou sem cabecalho.\n");
        return false;
    }

    char *colunas[MAX_CABECALHO];
    size_t n_colunas = csv_dividir(linha, colunas, MAX_CABECALHO);
    if (n_colunas != NUM_CAMPOS) {
        free(linha);
        fclose(arquivo);
        fprintf(stderr, "Reader NASA: cabecalho CSV invalido.\n");
        return false;
    }

    int indice_chave = localizar_coluna(colunas, n_colunas, config_get_key(config));
    if (indice_chave < 0 || !item_nasa_tem_campo(config_get_key(config))) {
        fprintf(stderr, "Reader NASA: coluna '%s' nao existe no dataset.\n",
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
            fprintf(stderr, "Reader NASA: registro %zu possui formato invalido.\n",
                    reader_metricas_input(metricas));
            continue;
        }

        ITEM_NASA *nasa = item_da_linha(campos);
        if (nasa == NULL) continue;

        char *chave = item_nasa_chave(nasa, config_get_key(config));
        bool inserido = chave != NULL &&
                        estrutura_inserir(arvore, chave, (long long)offset);
        free(chave);
        item_nasa_apagar(&nasa);

        if (!inserido) {
            free(linha);
            fclose(arquivo);
            fprintf(stderr, "Reader NASA: falha ao inserir registro %zu.\n",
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
