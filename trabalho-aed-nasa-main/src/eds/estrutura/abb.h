#ifndef ABB_H
#define ABB_H

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

#include "item.h"

typedef struct abb_ ABB;

// Cria uma ABB com o tipo de comparação definido pela coluna.
ABB *abb_criar(TipoChave tipo_chave);

// Insere uma chave e seu offset, agrupando chaves repetidas no mesmo nó.
bool abb_inserir(ABB *abb, const char *chave, long long offset);

// Busca uma chave e devolve o item associado, sem transferir sua posse.
const ITEM *abb_buscar(const ABB *abb, const char *chave);

// Acessores de quantidade de chaves, altura e operações realizadas.
size_t abb_num_chaves(const ABB *abb);
int abb_altura(const ABB *abb);
size_t abb_comparacoes(const ABB *abb);
size_t abb_rotacoes(const ABB *abb);
size_t abb_recores(const ABB *abb);

// Persiste e restaura a topologia da ABB em formato binário.
bool abb_salvar(const ABB *abb, FILE *arquivo);
ABB *abb_carregar(FILE *arquivo, TipoChave tipo_chave);

// Libera todos os nós e itens da ABB.
void abb_apagar(ABB **abb);

#endif
