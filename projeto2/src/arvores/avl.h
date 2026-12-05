#ifndef AVL_H
#define AVL_H

#include <stdbool.h>
#include "item.h"

typedef struct avl_ AVL;

AVL *avl_criar(void);
bool avl_adicionar(AVL *avl, ITEM *item);
void avl_pre_order(AVL *avl);
void avl_buscar_altura(AVL *avl, int x);
void avl_apagar(AVL **avl);

#endif