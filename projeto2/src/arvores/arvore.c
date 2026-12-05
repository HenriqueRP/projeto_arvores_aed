#include "abb.h"
#include "avl.h"
#include "red_black.h"
#include <stdlib.h>
#include <string.h>

struct arvore_ {
    ArvoreTipo tipo;
    union {
        ABB *abb;
        AVL avl;
        RBT rb;
    } tad;
    Balanceada *base; /* Aponta para o TAD ativo. Na ABB fica nulo. */
};

static const char *const nomes[] = {"abb", "avl", "rubro_negra"};

/* O terminal e o cabeçalho do índice usam os mesmos nomes. */
bool arvore_tipo(const char *nome, ArvoreTipo *tipo) {
    if (!nome || !tipo) return false;
    for (int i = ARVORE_ABB; i <= ARVORE_RUBRO_NEGRA; i++) {
        if (strcmp(nome, nomes[i]) == 0) {
            *tipo = i;
            return true;
        }
    }
    return false;
}

/* Recupera o nome da estrutura que de fato foi criada. */
const char *arvore_nome(const ARVORE *a) {
    return a ? nomes[a->tipo] : NULL;
}

/* Só o TAD escolhido ocupa o espaço da união. A altura inicial
 * segue a mesma convenção nas três árvores. */
ARVORE *arvore_criar(ArvoreTipo tipo, ArvoreComparar comparar) {
    if (!comparar || (unsigned)tipo > ARVORE_RUBRO_NEGRA) return NULL;
    ARVORE *a = calloc(1, sizeof *a);
    if (!a) return NULL;
    a->tipo = tipo;
    if (tipo == ARVORE_ABB) {
        a->tad.abb = abb_criar(comparar);
        if (!a->tad.abb) {
            free(a);
            return NULL;
        }
    } else {
        a->base = tipo == ARVORE_AVL ? &a->tad.avl.base : &a->tad.rb.base;
        *a->base = (Balanceada){.comparar = comparar, .medidas.altura = -1};
    }
    return a;
}

/* Cada árvore corrige seus próprios ramos após inserir a chave. */
bool arvore_inserir(ARVORE *a, const char *chave, uint64_t offset) {
    if (!a) return false;
    switch (a->tipo) {
        case ARVORE_ABB: return abb_adicionar(a->tad.abb, chave, offset);
        case ARVORE_AVL: return avl_adicionar(&a->tad.avl, chave, offset);
        case ARVORE_RUBRO_NEGRA: return arvore_rb_adicionar(&a->tad.rb, chave, offset);
    }
    return false;
}

/* A busca empresta o item ao chamador enquanto a árvore existir. */
const ITEM *arvore_buscar(ARVORE *a, const char *chave) {
    if (!a) return NULL;
    return a->base ? balanceada_buscar(a->base, chave) : abb_buscar(a->tad.abb, chave);
}

/* Copiamos as medidas para que possam ser usadas após fechar o índice. */
bool arvore_metricas(const ARVORE *a, ArvoreMetricas *destino) {
    if (!a || !destino) return false;
    if (!a->base) return abb_metricas(a->tad.abb, destino);
    *destino = a->base->medidas;
    return true;
}

/* A ABB mantém a liberação iterativa para suportar ramos longos. */
void arvore_apagar(ARVORE **a) {
    if (!a || !*a) return;
    if ((*a)->base) liberar_ramo((*a)->base->raiz);
    else abb_apagar(&(*a)->tad.abb);
    free(*a);
    *a = NULL;
}

/* O tipo determina como preencher o campo de balanceamento de cada nó. */
bool arvore_salvar(const ARVORE *a, Fluxo *f) {
    if (!a->base) return abb_salvar(a->tad.abb, f);
    return gravar_ramo(a->base->raiz, f, a->tipo == ARVORE_RUBRO_NEGRA);
}

/* O cabeçalho já escolheu o TAD antes de chegarmos ao primeiro nó. */
bool arvore_restaurar(ARVORE *a, Fluxo *f, uint64_t tamanho) {
    if (!a->base) return abb_restaurar(a->tad.abb, f, tamanho);
    return balanceada_restaurar(a->base, f, tamanho, a->tipo == ARVORE_RUBRO_NEGRA);
}
