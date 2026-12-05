#ifndef CONFIG_H
#define CONFIG_H

#include <stdbool.h>
#include <stddef.h>
#include "arvore.h"

typedef enum {
    MODO_INDEXAR = 0,
    MODO_BUSCAR = 1
} ModoExecucao;

typedef struct config_ Config;

// Interpreta os argumentos --mode, --reader, --input, --tree, --key,
// --index, --query, --output e --limit.
Config *config_criar(int argc, char **argv);

// Acessores da configuracao; caminhos permanecem emprestados de argv.
ModoExecucao config_get_modo(const Config *config);
const char *config_get_reader(const Config *config);
const char *config_get_input(const Config *config);
const char *config_get_tree_nome(const Config *config);
TipoArvore config_get_tree(const Config *config);
const char *config_get_key(const Config *config);
const char *config_get_query(const Config *config);
const char *config_get_output(const Config *config);
size_t config_num_indices(const Config *config);
const char *config_get_index(const Config *config, size_t indice);
int config_get_limit(const Config *config);

// Libera o vetor interno de índices e a configuracao.
void config_apagar(Config **config);

#endif
