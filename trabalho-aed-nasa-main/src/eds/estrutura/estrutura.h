#ifndef ESTRUTURA_H
#define ESTRUTURA_H

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

#include "arvore.h"
#include "item.h"

typedef struct estrutura_ Estrutura;

// Cria a ABB, AVL ou rubro-negra escolhida para a coluna indexada.
Estrutura *estrutura_criar(TipoArvore tipo, TipoChave tipo_chave);

// Insere uma associação chave -> offset na árvore selecionada.
bool estrutura_inserir(Estrutura *estrutura, const char *chave, long long offset);

// Busca uma chave e devolve o item associado, sem transferir sua posse.
const ITEM *estrutura_buscar(const Estrutura *estrutura, const char *chave);

// Acessores das métricas e dos tipos da árvore selecionada.
size_t estrutura_num_chaves(const Estrutura *estrutura);
int estrutura_altura(const Estrutura *estrutura);
size_t estrutura_comparacoes(const Estrutura *estrutura);
size_t estrutura_rotacoes(const Estrutura *estrutura);
size_t estrutura_recores(const Estrutura *estrutura);
TipoArvore estrutura_tipo(const Estrutura *estrutura);
TipoChave estrutura_tipo_chave(const Estrutura *estrutura);

// Persiste ou restaura a topologia por meio do TAD específico.
bool estrutura_salvar(const Estrutura *estrutura, FILE *arquivo);
Estrutura *estrutura_carregar(FILE *arquivo, TipoArvore tipo, TipoChave tipo_chave);

// Libera a estrutura e todos os recursos que ela administra.
void estrutura_apagar(Estrutura **estrutura);

#endif
