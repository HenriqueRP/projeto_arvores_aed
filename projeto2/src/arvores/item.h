#ifndef ITEM_H
#define ITEM_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Cada chave tem um único item. Os offsets são posições em bytes a
 * partir do início do CSV, inclusive quando duas linhas são idênticas. */
typedef struct item_ ITEM;

/* Copia a chave e guarda a primeira posição. O leitor já pode reutilizar
 * seu buffer ao voltar desta função. A string vazia é válida.
 * Retorna NULL para chave nula ou falha de alocação. */
ITEM *item_criar(const char *chave, uint64_t offset);

/* Acrescenta uma posição na ordem de chegada. Se falhar, mantém o item
 * como estava. A eliminação de resultados repetidos cabe à consulta. */
bool item_adicionar_offset(ITEM *item, uint64_t offset);

/* A chave pertence ao item e vale até sua destruição. Item nulo dá NULL. */
const char *item_chave(const ITEM *item);

/* Informa quantas posições podem ser consultadas. Item nulo dá zero. */
size_t item_quantidade_offsets(const ITEM *item);

/* Copia a posição de índice i, começando em zero. Em caso de erro,
 * retorna false e deixa o destino intacto. O offset zero é válido. */
bool item_offset(const ITEM *item, size_t i, uint64_t *destino);

/* Libera o item e zera o ponteiro do dono. Aceita ponteiro nulo. */
void item_apagar(ITEM **item);

#endif
