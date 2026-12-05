#ifndef RUBRO_NEGRA_H
#define RUBRO_NEGRA_H

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

#include "item.h"

typedef struct rubro_negra_ RubroNegra;

// Cria uma árvore rubro-negra com o comparador definido pela coluna.
RubroNegra *rubro_negra_criar(TipoChave tipo_chave);

// Insere uma chave e seu offset, agrupando chaves repetidas no mesmo nó.
bool rubro_negra_inserir(RubroNegra *arvore, const char *chave, long long offset);

// Busca uma chave e devolve o item associado, sem transferir sua posse.
const ITEM *rubro_negra_buscar(const RubroNegra *arvore, const char *chave);

// Acessores de quantidade de chaves, altura e operações realizadas.
size_t rubro_negra_num_chaves(const RubroNegra *arvore);
int rubro_negra_altura(const RubroNegra *arvore);
size_t rubro_negra_comparacoes(const RubroNegra *arvore);
size_t rubro_negra_rotacoes(const RubroNegra *arvore);
size_t rubro_negra_recores(const RubroNegra *arvore);

// Persiste e restaura a topologia, as alturas e as cores da rubro-negra.
bool rubro_negra_salvar(const RubroNegra *arvore, FILE *arquivo);
RubroNegra *rubro_negra_carregar(FILE *arquivo, TipoChave tipo_chave);

// Libera todos os nós e itens da rubro-negra.
void rubro_negra_apagar(RubroNegra **arvore);

#endif
