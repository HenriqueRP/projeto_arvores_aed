#ifndef READER_H
#define READER_H

#include <stdbool.h>
#include <stddef.h>

#include "config.h"
#include "estrutura.h"

// MetricasIndexacao e opaco: seus contadores so podem ser acessados pelo TAD.
typedef struct metricas_indexacao MetricasIndexacao;

// Cria, consulta, atualiza e libera as metricas de leitura.
MetricasIndexacao *reader_metricas_criar(void);
void reader_metricas_apagar(MetricasIndexacao **metricas);
void reader_metricas_resetar(MetricasIndexacao *metricas);
size_t reader_metricas_input(const MetricasIndexacao *metricas);
size_t reader_metricas_indexed(const MetricasIndexacao *metricas);
void reader_metricas_inc_input(MetricasIndexacao *metricas);
void reader_metricas_inc_indexed(MetricasIndexacao *metricas);

// Seleciona o reader do dataset e constroi o indice lendo um registro por vez.
bool reader_indexar(Estrutura *arvore, const Config *config,
                    MetricasIndexacao *metricas);

// Define o tipo de comparacao da chave segundo o esquema dos dois datasets.
TipoChave reader_tipo_chave(const char *reader, const char *coluna);

// Retorna o delimitador CSV correspondente ao dataset.
char reader_delimitador(const char *reader);

#endif
