#ifndef REPORT_H
#define REPORT_H

#include <stdbool.h>

#include "reader.h"
#include "search.h"
#include "estrutura.h"

// Imprime as métricas exigidas para a construção do índice.
void report_indexacao(bool sucesso, const Config *config,
                      const MetricasIndexacao *leitura,
                      const Estrutura *arvore, double build_ms,
                      double save_index_ms);

// Imprime as métricas exigidas para a busca simples ou complexa.
void report_busca(bool sucesso, const MetricasBusca *metricas);

#endif
