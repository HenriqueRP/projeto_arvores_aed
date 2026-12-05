#define _POSIX_C_SOURCE 200809L
#include "query.h"

#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char *coluna;
    char *valor;
} ChaveQuery;

struct query_ {
    ChaveQuery *chaves;
    size_t quantidade;
    size_t capacidade;
};

// Remove espaços externos e devolve uma cópia independente do texto.
static char *texto_limpar_copiar(const char *texto) {
    if (texto == NULL) return NULL;
    while (isspace((unsigned char)*texto)) texto++;
    size_t tamanho = strlen(texto);
    while (tamanho > 0 && isspace((unsigned char)texto[tamanho - 1])) tamanho--;

    if (tamanho >= 2 && texto[0] == '"' && texto[tamanho - 1] == '"') {
        texto++;
        tamanho -= 2;
    }

    char *copia = malloc(tamanho + 1);
    if (copia == NULL) return NULL;
    memcpy(copia, texto, tamanho);
    copia[tamanho] = '\0';
    return copia;
}

// Acrescenta uma chave ao vetor dinâmico de consultas.
static bool query_adicionar(Query *query, char *coluna, char *valor) {
    if (query == NULL || coluna == NULL || valor == NULL) return false;
    if (query->quantidade == query->capacidade) {
        size_t nova_capacidade = query->capacidade == 0 ? 8 : query->capacidade * 2;
        ChaveQuery *novo = realloc(query->chaves,
                                   nova_capacidade * sizeof(*query->chaves));
        if (novo == NULL) return false;
        query->chaves = novo;
        query->capacidade = nova_capacidade;
    }
    query->chaves[query->quantidade].coluna = coluna;
    query->chaves[query->quantidade].valor = valor;
    query->quantidade++;
    return true;
}

// Interpreta cada linha KEY|coluna|valor do arquivo de consulta.
Query *query_parse(const char *caminho) {
    if (caminho == NULL) return NULL;
    FILE *arquivo = fopen(caminho, "r");
    if (arquivo == NULL) {
        perror("Query: nao foi possivel abrir o arquivo de consultas");
        return NULL;
    }

    Query *query = calloc(1, sizeof(*query));
    if (query == NULL) { fclose(arquivo); return NULL; }

    char *linha = NULL;
    size_t capacidade = 0;
    ssize_t lidos;
    size_t numero_linha = 0;
    bool sucesso = true;

    while ((lidos = getline(&linha, &capacidade, arquivo)) >= 0) {
        (void)lidos;
        numero_linha++;
        linha[strcspn(linha, "\r\n")] = '\0';

        char *inicio = linha;
        while (isspace((unsigned char)*inicio)) inicio++;
        if (*inicio == '\0' || *inicio == '#') continue;

        char *primeiro = strchr(inicio, '|');
        if (primeiro == NULL) { sucesso = false; break; }
        *primeiro = '\0';
        char *segundo = strchr(primeiro + 1, '|');
        if (segundo == NULL) { sucesso = false; break; }
        *segundo = '\0';

        char *tipo = texto_limpar_copiar(inicio);
        char *coluna = texto_limpar_copiar(primeiro + 1);
        char *valor = texto_limpar_copiar(segundo + 1);
        bool formato_valido = tipo != NULL && strcmp(tipo, "KEY") == 0;
        free(tipo);

        if (!formato_valido || coluna == NULL || valor == NULL || *coluna == '\0') {
            free(coluna);
            free(valor);
            sucesso = false;
            break;
        }
        if (!query_adicionar(query, coluna, valor)) {
            free(coluna);
            free(valor);
            sucesso = false;
            break;
        }
    }

    if (ferror(arquivo)) sucesso = false;
    free(linha);
    fclose(arquivo);

    if (!sucesso || query->quantidade == 0) {
        fprintf(stderr, "Query: formato invalido na linha %zu (esperado KEY|coluna|valor).\n",
                numero_linha);
        query_apagar(&query);
        return NULL;
    }
    return query;
}

// Acessores das chaves consultadas.
size_t query_num_chaves(const Query *query) {
    return query == NULL ? 0 : query->quantidade;
}
const char *query_get_coluna(const Query *query, size_t indice) {
    if (query == NULL || indice >= query->quantidade) return NULL;
    return query->chaves[indice].coluna;
}
const char *query_get_valor(const Query *query, size_t indice) {
    if (query == NULL || indice >= query->quantidade) return NULL;
    return query->chaves[indice].valor;
}

// Libera todas as colunas e valores lidos do arquivo de consulta.
void query_apagar(Query **query) {
    if (query == NULL || *query == NULL) return;
    for (size_t i = 0; i < (*query)->quantidade; i++) {
        free((*query)->chaves[i].coluna);
        free((*query)->chaves[i].valor);
    }
    free((*query)->chaves);
    free(*query);
    *query = NULL;
}
