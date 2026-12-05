#ifndef QUERY_H
#define QUERY_H

#include <stddef.h>

typedef struct query_ Query;

// Interpreta linhas no formato KEY|coluna|valor.
Query *query_parse(const char *arquivo);

// Acessores das chaves consultadas.
size_t query_num_chaves(const Query *query);
const char *query_get_coluna(const Query *query, size_t indice);
const char *query_get_valor(const Query *query, size_t indice);

// Libera todas as colunas e valores lidos do arquivo de consulta.
void query_apagar(Query **query);

#endif
