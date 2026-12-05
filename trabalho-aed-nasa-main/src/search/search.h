#ifndef SEARCH_H
#define SEARCH_H

#include <stdbool.h>
#include <stddef.h>

#include "config.h"

typedef enum {
    SEARCH_OK,
    SEARCH_ARGUMENTOS_INVALIDOS,
    SEARCH_FALHA_INDICE,
    SEARCH_COLUNA_SEM_INDICE,
    SEARCH_FALHA_BUSCA,
    SEARCH_FALHA_EXPORTACAO
} ResultadoSearch;

// MetricasBusca e opaco: os campos so sao manipulados pelo proprio TAD.
typedef struct metricas_busca MetricasBusca;

// Cria, consulta e libera as metricas da operacao de busca.
MetricasBusca *search_metricas_criar(void);
void search_metricas_apagar(MetricasBusca **metricas);
size_t search_metricas_indices(const MetricasBusca *metricas);
size_t search_metricas_chaves(const MetricasBusca *metricas);
size_t search_metricas_comparacoes(const MetricasBusca *metricas);
size_t search_metricas_offsets(const MetricasBusca *metricas);
size_t search_metricas_saida(const MetricasBusca *metricas);
double search_metricas_load_ms(const MetricasBusca *metricas);
double search_metricas_search_ms(const MetricasBusca *metricas);
double search_metricas_fetch_ms(const MetricasBusca *metricas);
double search_metricas_write_ms(const MetricasBusca *metricas);
double search_metricas_total_ms(const MetricasBusca *metricas);

// Carrega indices persistidos, executa buscas simples/complexas e exporta offsets.
ResultadoSearch search_executar(const Config *config, MetricasBusca *metricas);

#endif
