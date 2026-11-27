#ifndef ABB_H
#define ABB_H

#include <stdbool.h>
#include "item.h"

typedef struct abb_ ABB;

/*
 * A comparacao deve retornar:
 *   < 0, se a < b;
 *   = 0, se a == b;
 *   > 0, se a > b.
 *
 * A ABB nao conhece a representacao interna do ITEM. A funcao de comparacao
 * e fornecida pelo modulo que utiliza a arvore.
 */
typedef int (*ABBComparar)(const ITEM *a, const ITEM *b);

/* Retorna false para interromper o percurso. */
typedef bool (*ABBVisitar)(const ITEM *item, void *contexto);

ABB *abb_criar(void);
bool abb_adicionar(ABB *abb, ITEM *item, ABBComparar comparar);
ITEM *abb_buscar(const ABB *abb, const ITEM *chave, ABBComparar comparar);
int abb_tamanho(const ABB *abb);

/* Percurso em ordem: visita os itens em ordem crescente. */
bool abb_em_ordem(const ABB *abb, ABBVisitar visitar, void *contexto);

void abb_apagar(ABB **abb);

#endif
