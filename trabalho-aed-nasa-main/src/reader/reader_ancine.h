#ifndef READER_ANCINE_H
#define READER_ANCINE_H

#include "reader.h"

// Le o CSV da ANCINE, cria ITEM_ANCINE por registro e insere a chave no indice.
bool reader_ancine_indexar(Estrutura *arvore, const Config *config,
                           MetricasIndexacao *metricas);

#endif
