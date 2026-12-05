#ifndef ITEM_H
#define ITEM_H

#include <stdbool.h>
#include <stddef.h>

// Tipo usado para comparar a chave conforme a coluna indexada.
typedef enum {
    CHAVE_TEXTO = 0,
    CHAVE_NUMERO = 1,
    CHAVE_BOOLEANO = 2
} TipoChave;

typedef struct item ITEM;

// Cria um item de índice com uma chave e seu primeiro offset.
ITEM *item_criar(const char *chave, TipoChave tipo, long long offset);

// Acrescenta outro registro à mesma chave, sem duplicar o nó da árvore.
bool item_adicionar_offset(ITEM *item, long long offset);

// Compara a chave armazenada com um valor externo usando o tipo configurado.
int item_comparar(const ITEM *item, const char *chave);

// Acessores da chave e da coleção de offsets.
const char *item_get_chave(const ITEM *item);
TipoChave item_get_tipo(const ITEM *item);
size_t item_num_offsets(const ITEM *item);
long long item_get_offset(const ITEM *item, size_t indice);

// Libera a chave, os offsets e o próprio item.
void item_apagar(ITEM **item);

#endif
