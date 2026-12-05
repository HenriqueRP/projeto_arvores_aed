#ifndef AVL_H
#define AVL_H
#include "balanceada.h"

/* TAD interno. A interface pública fica em arvore.h. */
typedef struct { Balanceada base; } AVL;
bool avl_adicionar(AVL *avl, const char *chave, uint64_t offset);
#endif
