#ifndef READER_NASA_H
#define READER_NASA_H

#include "reader.h"

// Le o CSV da NASA, cria ITEM_NASA por registro e insere a chave no indice.
bool reader_nasa_indexar(Estrutura *arvore, const Config *config,
                         MetricasIndexacao *metricas);

#endif
