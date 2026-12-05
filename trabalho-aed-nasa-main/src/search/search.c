#define _POSIX_C_SOURCE 200809L
#include "search.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "query.h"
#include "writer.h"
#include "item.h"
#include "estrutura.h"

// A definicao das metricas permanece restrita a este arquivo.
struct metricas_busca {
    size_t index_count;
    size_t query_keys;
    size_t search_comparisons;
    size_t matched_offsets;
    size_t output_records;
    double load_index_ms;
    double search_ms;
    double fetch_ms;
    double write_ms;
    double total_ms;
};

// Cria a estrutura de metricas inicialmente zerada.
MetricasBusca *search_metricas_criar(void) {
    return calloc(1, sizeof(MetricasBusca));
}

// Libera as metricas sem interferir na busca ou nos indices.
void search_metricas_apagar(MetricasBusca **metricas) {
    if (metricas == NULL || *metricas == NULL) return;
    free(*metricas);
    *metricas = NULL;
}

// Acessores das contagens e dos tempos medidos pela busca.
size_t search_metricas_indices(const MetricasBusca *m) { return m == NULL ? 0 : m->index_count; }
size_t search_metricas_chaves(const MetricasBusca *m) { return m == NULL ? 0 : m->query_keys; }
size_t search_metricas_comparacoes(const MetricasBusca *m) { return m == NULL ? 0 : m->search_comparisons; }
size_t search_metricas_offsets(const MetricasBusca *m) { return m == NULL ? 0 : m->matched_offsets; }
size_t search_metricas_saida(const MetricasBusca *m) { return m == NULL ? 0 : m->output_records; }
double search_metricas_load_ms(const MetricasBusca *m) { return m == NULL ? 0.0 : m->load_index_ms; }
double search_metricas_search_ms(const MetricasBusca *m) { return m == NULL ? 0.0 : m->search_ms; }
double search_metricas_fetch_ms(const MetricasBusca *m) { return m == NULL ? 0.0 : m->fetch_ms; }
double search_metricas_write_ms(const MetricasBusca *m) { return m == NULL ? 0.0 : m->write_ms; }
double search_metricas_total_ms(const MetricasBusca *m) { return m == NULL ? 0.0 : m->total_ms; }

// Vetor temporário de posições físicas encontradas nas árvores.
typedef struct {
    long long *dados;
    size_t quantidade;
    size_t capacidade;
} VetorOffsets;

// Retorna o relógio monotônico em segundos.
static double agora_segundos(void) {
    struct timespec tempo;
    if (clock_gettime(CLOCK_MONOTONIC, &tempo) != 0) return 0.0;
    return (double)tempo.tv_sec + (double)tempo.tv_nsec / 1000000000.0;
}

// Acrescenta offsets encontrados sem carregar os registros do dataset.
static bool offsets_adicionar(VetorOffsets *vetor, const ITEM *item) {
    if (vetor == NULL || item == NULL) return true;
    size_t quantidade = item_num_offsets(item);
    if (quantidade > SIZE_MAX - vetor->quantidade) return false;
    size_t necessario = vetor->quantidade + quantidade;
    if (necessario > vetor->capacidade) {
        size_t nova_capacidade = vetor->capacidade == 0 ? 64 : vetor->capacidade;
        while (nova_capacidade < necessario) {
            if (nova_capacidade > SIZE_MAX / 2) { nova_capacidade = necessario; break; }
            nova_capacidade *= 2;
        }
        if (nova_capacidade > SIZE_MAX / sizeof(*vetor->dados)) return false;
        long long *novo = realloc(vetor->dados, nova_capacidade * sizeof(*novo));
        if (novo == NULL) return false;
        vetor->dados = novo;
        vetor->capacidade = nova_capacidade;
    }
    for (size_t i = 0; i < quantidade; i++)
        vetor->dados[vetor->quantidade++] = item_get_offset(item, i);
    return true;
}

// Compara offsets numericamente para ordenar e eliminar duplicatas físicas.
static int comparar_offsets(const void *a, const void *b) {
    long long x = *(const long long *)a;
    long long y = *(const long long *)b;
    return (x > y) - (x < y);
}

// Ordena os offsets e mantém uma única ocorrência de cada posição em disco.
static size_t offsets_deduplicar(VetorOffsets *vetor) {
    if (vetor == NULL || vetor->quantidade == 0) return 0;
    qsort(vetor->dados, vetor->quantidade, sizeof(*vetor->dados), comparar_offsets);
    size_t unicos = 1;
    for (size_t i = 1; i < vetor->quantidade; i++) {
        if (vetor->dados[i] != vetor->dados[unicos - 1])
            vetor->dados[unicos++] = vetor->dados[i];
    }
    vetor->quantidade = unicos;
    return unicos;
}

// Localiza o índice cuja coluna corresponde à consulta atual.
static IndiceArquivo *localizar_indice(IndiceArquivo **indices, size_t n_indices,
                                       const char *coluna) {
    for (size_t i = 0; i < n_indices; i++) {
        if (strcmp(writer_indice_coluna(indices[i]), coluna) == 0)
            return indices[i];
    }
    return NULL;
}

// Libera todos os índices carregados, inclusive quando uma etapa falha.
static void apagar_indices(IndiceArquivo **indices, size_t quantidade) {
    if (indices == NULL) return;
    for (size_t i = 0; i < quantidade; i++) writer_indice_apagar(&indices[i]);
    free(indices);
}

// Carrega índices persistidos, executa a união das buscas e exporta os registros.
ResultadoSearch search_executar(const Config *config, MetricasBusca *metricas) {
    if (metricas != NULL) memset(metricas, 0, sizeof(*metricas));
    if (config == NULL || metricas == NULL ||
        config_get_modo(config) != MODO_BUSCAR || config_num_indices(config) == 0)
        return SEARCH_ARGUMENTOS_INVALIDOS;

    Query *query = query_parse(config_get_query(config));
    if (query == NULL) return SEARCH_ARGUMENTOS_INVALIDOS;
    metricas->query_keys = query_num_chaves(query);
    metricas->index_count = config_num_indices(config);

    IndiceArquivo **indices = calloc(metricas->index_count, sizeof(*indices));
    if (indices == NULL) {
        query_apagar(&query);
        return SEARCH_FALHA_INDICE;
    }

    double total_inicio = agora_segundos();
    double inicio = agora_segundos();
    size_t carregados = 0;
    ResultadoSearch estado = SEARCH_OK;

    for (size_t i = 0; i < metricas->index_count; i++) {
        indices[i] = writer_carregar_indice(config_get_index(config, i),
                                            config_get_reader(config),
                                            config_get_input(config));
        if (indices[i] == NULL) {
            estado = SEARCH_FALHA_INDICE;
            break;
        }
        carregados++;

        // Índices distintos devem representar colunas diferentes.
        for (size_t j = 0; j < i; j++) {
            if (strcmp(writer_indice_coluna(indices[i]),
                       writer_indice_coluna(indices[j])) == 0) {
                fprintf(stderr, "Search: foi fornecido mais de um indice para a mesma coluna.\n");
                estado = SEARCH_FALHA_INDICE;
                break;
            }
        }
        if (estado != SEARCH_OK) break;
    }
    double fim = agora_segundos();
    metricas->load_index_ms = (fim - inicio) * 1000.0;

    VetorOffsets offsets = {0};
    if (estado == SEARCH_OK) {
        inicio = agora_segundos();
        for (size_t i = 0; i < query_num_chaves(query); i++) {
            const char *coluna = query_get_coluna(query, i);
            const char *valor = query_get_valor(query, i);
            IndiceArquivo *indice = localizar_indice(indices, carregados, coluna);
            if (indice == NULL) {
                fprintf(stderr,
                        "Search: a consulta usa a coluna '%s', mas nenhum indice foi fornecido.\n",
                        coluna);
                estado = SEARCH_COLUNA_SEM_INDICE;
                break;
            }

            const ITEM *item = estrutura_buscar(writer_indice_arvore(indice), valor);
            if (item != NULL && !offsets_adicionar(&offsets, item)) {
                estado = SEARCH_FALHA_BUSCA;
                break;
            }
        }
        offsets_deduplicar(&offsets);
        fim = agora_segundos();
        metricas->search_ms = (fim - inicio) * 1000.0;

        for (size_t i = 0; i < carregados; i++)
            metricas->search_comparisons +=
                estrutura_comparacoes(writer_indice_arvore(indices[i]));
        metricas->matched_offsets = offsets.quantidade;
    }

    if (estado == SEARCH_OK) {
        const char **caminhos = calloc(metricas->index_count, sizeof(*caminhos));
        if (caminhos == NULL) {
            estado = SEARCH_FALHA_EXPORTACAO;
        } else {
            for (size_t i = 0; i < metricas->index_count; i++)
                caminhos[i] = config_get_index(config, i);
            if (!writer_exportar_offsets(
                    config_get_input(config), config_get_output(config),
                    config_get_query(config), caminhos, metricas->index_count,
                    offsets.dados, offsets.quantidade,
                    &metricas->fetch_ms, &metricas->write_ms,
                    &metricas->output_records)) {
                estado = SEARCH_FALHA_EXPORTACAO;
            }
            free(caminhos);
        }
    }

    metricas->total_ms = (agora_segundos() - total_inicio) * 1000.0;
    free(offsets.dados);
    apagar_indices(indices, carregados);
    query_apagar(&query);
    return estado;
}
