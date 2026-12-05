#ifndef AVL_H
#define AVL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

#include "item.h"

typedef struct avl_ AVL;

// Cria uma AVL com o tipo de comparação definido pela coluna.
AVL *avl_criar(TipoChave tipo_chave);

// Insere uma chave e seu offset, agrupando chaves repetidas no mesmo nó.
bool avl_inserir(AVL *avl, const char *chave, long long offset);

// Busca uma chave e devolve o item associado, sem transferir sua posse.
const ITEM *avl_buscar(const AVL *avl, const char *chave);

// Acessores de quantidade de chaves, altura e operações realizadas.
size_t avl_num_chaves(const AVL *avl);
int avl_altura(const AVL *avl);
size_t avl_comparacoes(const AVL *avl);
size_t avl_rotacoes(const AVL *avl);
size_t avl_recores(const AVL *avl);

// Persiste e restaura a topologia da AVL, incluindo as alturas dos nós.
bool avl_salvar(const AVL *avl, FILE *arquivo);
AVL *avl_carregar(FILE *arquivo, TipoChave tipo_chave);

// Libera todos os nós e itens da AVL.
void avl_apagar(AVL **avl);

#endif
