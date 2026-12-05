#ifndef RED_BLACK_H
#define RED_BLACK_H
#include "balanceada.h"

/* A rubro-negra mantém as ligações vermelhas à esquerda. */
typedef struct { Balanceada base; } RBT;
bool arvore_rb_adicionar(RBT *rb, const char *chave, uint64_t offset);
#endif
