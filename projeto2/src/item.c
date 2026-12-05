#include "item.h"

#include <stdlib.h>
#include <string.h>

struct item_ {
    char *chave;
    uint64_t *offsets;
    size_t quantidade;
    size_t capacidade;
};

ITEM *item_criar(const char *chave, uint64_t offset) {
    if (!chave) {
        return NULL;
    }

    ITEM *item = malloc(sizeof *item);
    if (!item) {
        return NULL;
    }

    /* Começamos com os ponteiros nulos para que item_apagar também
     * consiga limpar uma criação interrompida no meio. */
    *item = (ITEM){0};
    size_t bytes = strlen(chave) + 1;
    item->chave = malloc(bytes);
    if (!item->chave || !item_adicionar_offset(item, offset)) {
        item_apagar(&item);
        return NULL;
    }

    memcpy(item->chave, chave, bytes);
    return item;
}

bool item_adicionar_offset(ITEM *item, uint64_t offset) {
    if (!item) {
        return false;
    }

    if (item->quantidade == item->capacidade) {
        /* Muitas chaves aparecem só uma vez. Reservamos uma posição
         * inicialmente e dobramos o espaço quando o vetor enche. */
        size_t limite = SIZE_MAX / sizeof *item->offsets;
        if (item->capacidade > limite / 2) {
            return false;
        }
        size_t nova = item->capacidade ? item->capacidade * 2 : 1;

        /* Se realloc falhar, o vetor antigo continua válido. Por isso
         * só trocamos o ponteiro depois de conferir o resultado. */
        uint64_t *vetor = realloc(item->offsets, nova * sizeof *vetor);
        if (!vetor) {
            return false;
        }
        item->offsets = vetor;
        item->capacidade = nova;
    }

    item->offsets[item->quantidade++] = offset;
    return true;
}

const char *item_chave(const ITEM *item) {
    return item ? item->chave : NULL;
}

size_t item_quantidade_offsets(const ITEM *item) {
    return item ? item->quantidade : 0;
}

bool item_offset(const ITEM *item, size_t i, uint64_t *destino) {
    if (!item || !destino || i >= item->quantidade) {
        return false;
    }
    *destino = item->offsets[i];
    return true;
}

void item_apagar(ITEM **item) {
    if (!item || !*item) {
        return;
    }
    free((*item)->chave);
    free((*item)->offsets);
    free(*item);
    *item = NULL;
}
