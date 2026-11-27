#include <stdlib.h>
#include <stdbool.h>
#include "abb.h"
#include "item.h"

typedef struct no_ NO;

struct no_ {
    NO *pai, *esq, *dir;
    ITEM *item;
};

struct abb_ {
    NO *raiz;
    int tam;
};

static NO *no_criar(ITEM *item) {
    if (item == NULL) {
        return NULL;
    }

    NO *novo = malloc(sizeof(NO));
    if (novo == NULL) {
        return NULL;
    }

    novo->pai = NULL;
    novo->esq = NULL;
    novo->dir = NULL;
    novo->item = item;

    return novo;
}

static void no_apagar(NO **no) {
    if (no == NULL || *no == NULL) {
        return;
    }

    free(*no);
    *no = NULL;
}

ABB *abb_criar(void) {
    ABB *nova = malloc(sizeof(ABB));
    if (nova == NULL) {
        return NULL;
    }

    nova->raiz = NULL;
    nova->tam = 0;

    return nova;
}

bool abb_adicionar(ABB *abb, ITEM *item, ABBComparar comparar) {
    if (abb == NULL || item == NULL || comparar == NULL) {
        return false;
    }

    NO *pai = NULL;
    NO *atual = abb->raiz;
    int ordem = 0;

    /* Localiza a posicao de insercao e rejeita chaves repetidas. */
    while (atual != NULL) {
        pai = atual;
        ordem = comparar(item, atual->item);

        if (ordem == 0) {
            return false;
        }

        if (ordem < 0) {
            atual = atual->esq;
        }
        else {
            atual = atual->dir;
        }
    }

    NO *novo = no_criar(item);
    if (novo == NULL) {
        return false;
    }

    novo->pai = pai;

    if (pai == NULL) {
        abb->raiz = novo;
    }
    else if (ordem < 0) {
        pai->esq = novo;
    }
    else {
        pai->dir = novo;
    }

    abb->tam++;
    return true;
}

ITEM *abb_buscar(const ABB *abb, const ITEM *chave, ABBComparar comparar) {
    if (abb == NULL || chave == NULL || comparar == NULL) {
        return NULL;
    }

    NO *atual = abb->raiz;
    while (atual != NULL) {
        int ordem = comparar(chave, atual->item);

        if (ordem == 0) {
            return atual->item;
        }

        if (ordem < 0) {
            atual = atual->esq;
        }
        else {
            atual = atual->dir;
        }
    }

    return NULL;
}

int abb_tamanho(const ABB *abb) {
    if (abb == NULL) {
        return 0;
    }

    return abb->tam;
}

static bool abb_em_ordem_privado(NO *no, ABBVisitar visitar,
                                 void *contexto) {
    if (no == NULL) {
        return true;
    }

    if (!abb_em_ordem_privado(no->esq, visitar, contexto)) {
        return false;
    }

    if (!visitar(no->item, contexto)) {
        return false;
    }

    return abb_em_ordem_privado(no->dir, visitar, contexto);
}

bool abb_em_ordem(const ABB *abb, ABBVisitar visitar, void *contexto) {
    if (abb == NULL || visitar == NULL) {
        return false;
    }

    return abb_em_ordem_privado(abb->raiz, visitar, contexto);
}

static void abb_apagar_privado(NO **no) {
    if (no == NULL || *no == NULL) {
        return;
    }

    abb_apagar_privado(&(*no)->esq);
    abb_apagar_privado(&(*no)->dir);

    item_apagar(&(*no)->item);
    no_apagar(no);
}

void abb_apagar(ABB **abb) {
    if (abb == NULL || *abb == NULL) {
        return;
    }

    abb_apagar_privado(&(*abb)->raiz);

    free(*abb);
    *abb = NULL;
}
