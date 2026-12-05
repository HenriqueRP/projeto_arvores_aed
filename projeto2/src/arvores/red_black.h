#ifndef RBT_H
#define RBT_H

#include <stdbool.h>
#include "item.h"

typedef struct redblack RBT;

RBT *arvore_rb_criar(void);
bool arvore_rb_adicionar(RBT *tree, ITEM *item);
void arvore_rb_buscar(RBT *tree, int x);
void arvore_rb_apagar(RBT **tree);

#endif