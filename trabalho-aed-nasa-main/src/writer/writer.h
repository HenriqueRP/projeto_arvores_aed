#ifndef WRITER_H
#define WRITER_H

#include <stdbool.h>
#include <stddef.h>

#include "config.h"
#include "estrutura.h"

typedef struct indice_arquivo_ IndiceArquivo;

// Salva metadados do dataset e a topologia completa da árvore em disco.
bool writer_salvar_indice(const Estrutura *arvore, const Config *config);

// Carrega um índice e verifica sua compatibilidade com dataset e reader.
IndiceArquivo *writer_carregar_indice(const char *caminho, const char *reader,
                                      const char *input);

// Acessores do índice carregado.
Estrutura *writer_indice_arvore(const IndiceArquivo *indice);
const char *writer_indice_coluna(const IndiceArquivo *indice);

// Libera o índice carregado e a árvore reconstruída.
void writer_indice_apagar(IndiceArquivo **indice);

// Exporta os registros por offset, preservando cabeçalho, delimitador e linhas.
bool writer_exportar_offsets(const char *input, const char *output,
                             const char *query_path,
                             const char *const *indices, size_t n_indices,
                             const long long *offsets, size_t quantidade,
                             double *fetch_ms, double *write_ms,
                             size_t *n_escritos);

#endif
